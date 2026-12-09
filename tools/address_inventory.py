#!/usr/bin/env python3
"""Inventory source address sites, retaining explicitly reviewed evidence.

This is a lexical work queue, not ABI validation or an exhaustive call graph.
Unknown dynamic/table coverage remains explicit per-source debt.
"""
from pathlib import Path
import re, sys, csv, hashlib, subprocess, collections, json, argparse
ROOT=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(ROOT/'tools'))
from nfsre import cppsrc, decls
parser=argparse.ArgumentParser(description='Снять текстовую адресную очередь; это не проверка ABI')
parser.add_argument('--output',type=Path,required=True,help='TSV реестра; исходники и baseline не изменяются')
parser.add_argument('--previous',type=Path,help='Прежний реестр; по умолчанию существующий --output')
args=parser.parse_args()
OUT=args.output.resolve()
if OUT.suffix!='.tsv' or (OUT.is_relative_to(ROOT) and not OUT.is_relative_to(ROOT/'docs')):
    parser.error('--output должен быть .tsv вне репозитория либо внутри docs/')
SHA=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip()
previous=args.previous.resolve() if args.previous else (OUT if OUT.exists() else None)
previous_rows=[]
if previous:
    with previous.open(newline='') as f:previous_rows=list(csv.DictReader(f,delimiter='\t'))

paths=sorted(p for p in (ROOT/'src').rglob('*') if p.suffix in ('.cpp','.h','.S'))
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def lexical(text,assembly=False):
    # Comments and strings blanked without changing offsets; strings retained separately.
    pat=re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
    a=list(text); strings=[]
    for m in pat.finditer(text):
        if m.group()[0] in '\"\'': strings.append((m.start(),m.end(),m.group()))
        for i in range(m.start(),m.end()):
            if a[i]!='\n': a[i]=' '
    if assembly:
        s=''.join(a)
        for m in re.finditer(r'(?m)#.*$',s):
            for i in range(m.start(),m.end()): a[i]=' '
    return ''.join(a),strings
texts={}; originals={}; strings={}; source_digests={}
for p in paths:
    raw=p.read_bytes();source_digests[p]=hashlib.sha256(raw).hexdigest()
    t=raw.decode('utf-8',errors='replace'); originals[p]=t; texts[p],strings[p]=lexical(t,p.suffix=='.S')
# Current parser yields candidates only; never consumes unresolved source tokens.
inst=cppsrc.template_instantiations(texts.values())
regpat=re.compile(r'\bNFS_(?:REPLACE|SHORT)\b')
def balanced(s,i,op='(',cl=')'):
    if i>=len(s) or s[i]!=op:return None
    depth=0
    for j in range(i,len(s)):
        if s[j]==op:depth+=1
        elif s[j]==cl:
            depth-=1
            if depth==0:return j
    return None

def invocation(s,end):
    i=end
    while i<len(s) and s[i].isspace():i+=1
    sig=''
    if i<len(s) and s[i]=='<':
        j=balanced(s,i,'<','>')
        if j is None:return '', '', 'unbalanced-template'
        sig=s[i+1:j];i=j+1
        while i<len(s) and s[i].isspace():i+=1
    j=balanced(s,i)
    if j is None:return sig,'','not-invocation-or-definition'
    return sig,s[i+1:j],'parsed'

def number(s):
    s=s.strip()
    if re.fullmatch(r'(?:0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*',s):
        return int(re.sub('[uUlL]+$','',s),16 if s.lower().startswith('0x') else 10)
    return None

def local_literal_address(text, name, offset):
    # Only a unique local constexpr literal whose every use is a bare address
    # operand in this SAME brace scope. No template/dynamic/constant folding.
    if not re.fullmatch(r'[A-Za-z_]\w*', name):return None
    ident=re.escape(name)
    declarations=list(re.finditer(r'\bconstexpr\s+unsigned(?:\s+int)?\s+(?P<name>'+ident+r')\s*=\s*(?P<value>(?:0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*)\s*;',text))
    if len(declarations)!=1:return None
    declaration=declarations[0]
    def scope(pos):
        enclosing=[i for i,c in enumerate(text[:pos]) if c=='{' and (end:=balanced(text,i,'{','}')) is not None and pos<end]
        return max(enclosing) if enclosing else None
    block=scope(declaration.start())
    if block is None or scope(offset)!=block or declaration.end()>offset:return None
    uses=list(re.finditer(r'\b(?:CodeAt|OriginalAt|CodeAddress|CodeNamed)(?:\s*<[^<>]*>)?\s*\(\s*(?P<name>'+ident+r')\s*\)',text))
    occurrences={m.start() for m in re.finditer(r'\b'+ident+r'\b',text)}
    if occurrences!={declaration.start('name')}|{m.start('name') for m in uses}:return None
    if not uses or any(scope(m.start())!=block or m.start()<declaration.end() for m in uses):return None
    value=number(declaration['value'])
    if value is None or not 0<=value<=0xffffffff:return None
    return value,declaration.start()

def address_template_text(text):
    # cppsrc's template head accepts no GNU attribute parentheses. Blank only
    # this witnessed declaration marker; retain offsets and UNKNOWN status.
    return re.sub(r'\b__attribute__\s*\(\(\s*always_inline\s*\)\)',
                  lambda m: ''.join('\n' if c == '\n' else ' ' for c in m.group()),
                  text)

def qualify(s,spans,pos):
    s=cppsrc.normalize_body_name(s.strip().strip('()').lstrip('&'))
    if s.startswith('nfs::'):return s
    space=cppsrc.namespace_at(spans,pos)
    return f'{space}::{s}' if space and '::' not in s else s
regs=collections.defaultdict(set);regsites=collections.defaultdict(list)
for p,s in texts.items():
    spans=cppsrc.namespace_spans(s)
    for m in regpat.finditer(s):
        _,arg,st=invocation(s,m.end()); a=cppsrc.split_template_args(arg)
        if len(a)<2 or number(a[0]) is None:continue
        name=qualify(','.join(a[1:]),spans,m.start()); addr=number(a[0])
        regs[name].add(addr);regsites[name].append(f'{p.relative_to(ROOT)}:{s.count(chr(10),0,m.start())+1}')
# Existing executable provenance, not evidence that current source was built.
exe=ROOT/'dist/rockport.exe'; exe_hash=digest(exe)
nm=subprocess.run(['i686-w64-mingw32-nm','--defined-only',str(exe)],capture_output=True,text=True,check=True)
if digest(exe)!=exe_hash:
    raise SystemExit('Exe изменился во время nm; повторите снятие после стабилизации сборки')
symbols={int(m.group(2)):m.group(1) for m in re.finditer(r'(?m)^([0-9a-fA-F]+)\s+\w\s+_?nfs_code_(\d+)$',nm.stdout)}
ninja=(ROOT/'build/exe/build.ninja').read_text();ninja_hash=digest(ROOT/'build/exe/build.ninja')
compiled={str(Path(m.group(1)).relative_to(ROOT)) for m in re.finditer(r'(?m)^build .*?: CXX_COMPILER\S* (\S+\.cpp) ',ninja) if m.group(1).startswith(str(ROOT))}
cols=['id','git_sha','source','line','column','offset','source_sha256','family','site_kind','subsystem','caller','caller_targets','target','candidate_targets','expression','signature','status','original_evidence','build_evidence','reason','dependencies']
rows=[]; counts=collections.Counter(); unresolved=collections.Counter()
def emit(p,pos,family,kind,caller='',calltargets='',target='',candidates='',expr='',sig='',reason='',deps=''):
    s=originals[p];line=s.count('\n',0,pos)+1;column=pos-(s.rfind('\n',0,pos)+1)+1;rel=str(p.relative_to(ROOT))
    parts=p.relative_to(ROOT/'src').parts
    subsystem=parts[1] if parts[0]=='game' else '/'.join(parts[:3] if parts[0]=='selfboot' and len(parts)>3 else parts[:2])
    b=''
    addr=number(target)
    if addr is not None and family!='NFS_ASM_DATA':
        b=f'symbol=0x{symbols[addr]}' if addr in symbols else 'symbol=absent'
    if family=='SOURCE_METADATA':b=('ninja=present' if rel in compiled else 'ninja=absent') if p.suffix=='.cpp' else 'membership=unresolved'
    source_digest=digest_cache[p] if family=='SOURCE_METADATA' else ''
    git_base=SHA if family=='INVENTORY_PROVENANCE' else ''
    row=[f'{rel}:{line}:{column}:{family}',git_base,rel,line,column,pos,source_digest,family,kind,subsystem,caller or 'UNKNOWN',calltargets,target or 'UNKNOWN',candidates,expr,sig,'OPEN','',b,reason.lstrip('; '),deps]
    rows.append(row);counts[family]+=1
    if not target:unresolved[family]+=1
pres=(ROOT/'src/core/preserve.h').read_text()
pnames=set(re.findall(r'(?m)^#define\s+(\w+)',pres))
token=re.compile(r'\b(?:CodeAt|OriginalAt|Named|CodeAddress|CodeNamed|NFS_BIND_CODE|NFS_BIND_ENTRY|NFS_ASM_(?:CODE|IMM|ENTRY|DATA|DIMM)|NFS_(?:KEEP|PASS|TAKE)\w*|LOCAL_(?:KEEP|PASS|TAKE)\w*|naked|__asm__|__asm|asm|nfs_code_\d+)\b')
digest_cache=source_digests
for p,s in texts.items():
    spans=cppsrc.namespace_spans(s);resolver=cppsrc.name_resolver(address_template_text(s),inst)
    # Caller name is a syntactic candidate, never an original-callsite address.
    regions=[]
    for m in decls._HEAD.finditer(s):
        if m.group(2)!='{':continue
        head=decls._ATTRIBUTE.sub(' ',m.group(1));head=decls._LEADING_MARKER.sub('',head)
        name=decls._split_name(head)
        if name and name not in decls._NOT_A_NAME and not head.startswith(('namespace','using','template','NFS_')):
            end=balanced(s,m.end()-1,'{','}')
            if end:regions.append((m.start(),end,qualify(name,spans,m.start())))
    def caller_at(pos):
        matches=[x for x in regions if x[0]<=pos<=x[1]]
        if not matches:return '', ''
        c=min(matches,key=lambda x:x[1]-x[0])[2]
        return c,';'.join(f'0x{v:08X}' for v in sorted(regs.get(c,())))
    for m in token.finditer(s):
        name=m.group();pos=m.start();sig,arg,parsed=invocation(s,m.end());caller,ct=caller_at(pos)
        lineprefix=s[s.rfind('\n',0,pos)+1:pos]
        kind='definition-token' if re.match(r'\s*#\s*define\s*$',lineprefix) else 'source-token'
        target='';cand='';deps='';reason=''
        if name in ('NFS_BIND_CODE','NFS_BIND_ENTRY'):
            a=cppsrc.split_template_args(arg)
            if a and number(a[0]) is not None:
                target=f'0x{number(a[0]):08X}';kind='registration';caller=qualify(','.join(a[1:]),spans,pos) if len(a)>1 else caller
                deps='body='+caller
            else:reason+='; определение макроса или адрес регистрации не разобран'
        elif name=='Named':
            body=qualify(arg,spans,pos)
            vals=sorted(regs.get(body,()))
            if len(vals)==1:target=f'0x{vals[0]:08X}'
            cand=';'.join(f'0x{v:08X}' for v in vals)
            deps='registration='+','.join(regsites.get(body,()))+';body='+body
            if len(vals)>1:reason+='; несколько регистраций; цель неоднозначна'
            elif not vals:reason+='; точная регистрация/invocation не найдена'
        elif name in ('CodeAt','OriginalAt','CodeAddress','CodeNamed','NFS_ASM_CODE','NFS_ASM_ENTRY'):
            n=number(arg)
            if n is not None:target=f'0x{n:08X}'
            else:
                literal=local_literal_address(s,arg.strip(),pos) if name in ('CodeAt','OriginalAt','CodeAddress','CodeNamed') else None
                if literal is not None:
                    value,declaration=literal;target=f'0x{value:08X}'
                    reason='Точная локальная constexpr literal цель; ABI и использование ответа не проверены'
                    deps='resolution=local-constexpr-literal;declaration-offset='+str(declaration)+';signature-and-callers=OPEN'
                else:
                    candidates=resolver(arg.strip(),pos) if re.fullmatch(r'[A-Za-z_]\w*',arg.strip()) else []
                    cand=';'.join(f'0x{v:08X}' for v in sorted(set(candidates)))
                    reason+='; адресное выражение/инстанцирования не разрешены'
                    deps='candidate-resolution=cppsrc.name_resolver;instantiations-unverified' if candidates else 'resolve-address-expression'
            if name=='NFS_ASM_ENTRY':kind='internal-asm-entry'
        elif name.startswith('nfs_code_'):
            target=f'0x{int(name[9:]):08X}';kind='code-label-or-table-reference'
            reason+='; роль label/table slot не разобрана'
        elif name=='NFS_ASM_DATA':
            n=number(arg)
            if n is not None:target=f'0x{n:08X}'
            if kind!='definition-token':kind='asm-data-reference'
            deps='target-kind=data;target-role=base-reference;resolve-asm-offset-access-and-linkage'
            reason='Лексическая база данных, не цель кода; suffix/offset, ширина, доступ и сборочное связывание не проверены' if n is not None else 'Адресное выражение данных не разрешено; инстанцирования не проверены'
        elif name in ('NFS_ASM_IMM','NFS_ASM_DIMM'):
            deps=('target-kind=data' if name=='NFS_ASM_DIMM' else 'target-kind=code')+';operand-index='+arg.strip()+';resolve-asm-constraints'
            reason='Номер asm operand не является целевым адресом; требуется сопоставить constraints'
        elif name in pnames or name.startswith('LOCAL_'):
            reason+='; ABI-макрос: callers/stack/expansion открыты'
            deps='src/core/preserve.h' if name in pnames else 'local-macro-definition'
            if not caller and kind!='definition-token':
                adapter_candidates=[qualify(a,spans,pos) for a in cppsrc.split_template_args(arg) if re.fullmatch(r'[A-Za-z_][\w:]*',a.strip())]
                adapter_candidates=[a for a in adapter_candidates if a in regs]
                if len(adapter_candidates)==1:
                    caller=adapter_candidates[0];ct=';'.join(f'0x{v:08X}' for v in sorted(regs[caller]))
                    deps+=';adapter-registration='+','.join(regsites[caller])
        elif name in ('asm','__asm','__asm__','naked'):
            _,raw_arg,_=invocation(originals[p],m.end())
            if name!='naked' and re.fullmatch(r'\s*"[A-Za-z_][\w.$]*"\s*',raw_arg):
                label=raw_arg.strip().strip(chr(34))
                name='ASM_DATA_SYMBOL_LABEL' if label.startswith(('rdata_','data_','bss_','nfs_data_')) else 'ASM_SYMBOL_LABEL';kind='symbol-label';arg=raw_arg
                reason='Роль asm-метки; не ABI-вызов'
            else:reason+='; inline asm или голый вход, классификация открыта'
        emit(p,pos,name,kind,caller,ct,target,cand,arg[:160],sig[:120],reason,deps)
    for m in re.finditer(r'(?m)^\s*#\s*include\s+[<"]core/preserve\.h[>"]', originals[p]):
        emit(p,m.start(),'PRESERVE_INCLUDE','include',expr=m.group(),reason='Включение preserve.h не означает использование переходника; macro expansion и зависимости TU не сверены',deps='src/core/preserve.h')
    named_spans=[m.span() for m in cppsrc.NAMED_CALL.finditer(s)]
    for m in re.finditer(r'&\s*(?:::)?nfs::[A-Za-z_][\w:]*(?:\s*<(?:[^<>]|<[^<>]*>)*>)?',s):
        if any(a<=m.start()<b for a,b in named_spans):continue
        c,ct=caller_at(m.start());body=cppsrc.normalize_body_name(re.sub(r'^&\s*','',m.group()))
        vals=sorted(regs.get(body,()))
        emit(p,m.start(),'ADDRESS_OF_REGISTERED_BODY' if vals else 'ADDRESS_OF_QUALIFIED_CANDIDATE','heuristic',c,ct,
             target=f'0x{vals[0]:08X}' if len(vals)==1 else '',candidates=';'.join(f'0x{v:08X}' for v in vals),expr=m.group(),
             reason='Адрес-кандидат: публикация callback/slot открыта',deps='registration='+','.join(regsites.get(body,())))
    # Explicit heuristic inventory is additive to full-file debt below.
    for m in re.finditer(r'\b(?:reinterpret_cast|static_cast)\s*<[^;{}\n]{0,180}(?:Fn|Proc|Callback|\(\s*\*)[^;{}\n]{0,100}>',s):
        c,ct=caller_at(m.start());emit(p,m.start(),'INDIRECT_CAST_CANDIDATE','heuristic',c,ct,expr=m.group(),reason='Косвенный cast: цель/slot/публикация открыты')
    for start,end,lit in strings[p]:
        for m in re.finditer(r'\b(?:call[l]?|jmp[l]?)\s+[^"\\]{1,100}',lit):
            c,ct=caller_at(start);emit(p,start+m.start(),'ASM_CONTROL_TRANSFER_CANDIDATE','heuristic',c,ct,expr=m.group(),reason='Asm transfer: цель/операнды/expansion открыты')
    if p.suffix=='.S':
        for m in re.finditer(r'(?m)^\s*([\w.$]+):|\b(?:call[l]?|jmp[l]?)\s+([^\n]+)',s):
            emit(p,m.start(),'ASSEMBLY_LABEL_OR_TRANSFER','heuristic',expr=m.group(),reason='Assembly entry/transfer: роль и контракт не установлены')
    emit(p,0,'SOURCE_METADATA','metadata',expr='source file snapshot',reason='Хеш рабочей копии; попадание header/S в сборку не установлено' if p.suffix!='.cpp' else 'Ninja membership; не доказательство соответствия exe')
    emit(p,0,'DYNAMIC_TABLE_COVERAGE_DEBT','file-debt',expr='all source outside enumerated address/asm tokens',reason='Открыт охват dynamic calls/callback/vtable, aliases/templates/macros/external ABI; нужен обход source+exe',deps='source-scan;compiled-callgraph;registration/slot-publication')
# Machine readable provenance as OPEN metadata, without inventing verified boundaries.
meta=paths[0]
emit(meta,0,'INVENTORY_PROVENANCE','metadata',expr=f'generator_sha256={digest(Path(__file__))};base_git_sha={SHA};source_tree_sha256={hashlib.sha256(chr(10).join(str(p.relative_to(ROOT))+chr(9)+digest_cache[p] for p in paths).encode()).hexdigest()};sources={len(paths)};cpp={sum(p.suffix==".cpp" for p in paths)};h={sum(p.suffix==".h" for p in paths)};S={sum(p.suffix==".S" for p in paths)};exe_sha256={exe_hash};ninja_sha256={ninja_hash};ninja_cpp={len(compiled)};exe_nfs_code_symbols={len(symbols)}',reason='Снимок рабочей копии поверх указанного HEAD; source_sha256 фиксирует файлы, включая незакоммиченные правки; снятие не назначает новые VERIFIED/CLOSED; соответствие exe исходникам не установлено',deps='python3 tools/address_inventory.py --output docs/ADDRESS-QUEUE.tsv;lexical comments/strings blanked;cppsrc.namespace_spans/name_resolver/normalize_body_name/template_instantiations;decls._HEAD syntactic callers;nm --defined-only dist/rockport.exe')
changed_sources=[str(p.relative_to(ROOT)) for p in paths if digest(p)!=digest_cache[p]]
if changed_sources:
    raise SystemExit('Исходники изменились во время снятия; повторите: '+', '.join(changed_sources))
# Evidence is keyed by the source site AND the whole source-file hash.
# A target name alone never authorizes copying reviewed status.
def site_key(row):
    return tuple(str(row[k]) for k in ('family','site_kind','source','line','column','expression','signature'))
prior_hash={r['source']:r['source_sha256'] for r in previous_rows if r['family']=='SOURCE_METADATA'}
# Explicit audit rows attach already reviewed scope receipts; they never infer ABI.
# A manual scope stays separate from lexical sites and file-wide dynamic debt.
invalid_manual_ids=set()
manual_proof_guards={}
manual_retained=manual_unvalidated=0
for old in previous_rows:
    if not old['family'].startswith('MANUAL_AUDIT_') or old['status']=='STALE':continue
    source=ROOT/old['source']
    if source not in digest_cache or old.get('source_sha256')!=digest_cache[source]:
        # Existing stale handling below preserves reviewed history, never current closure.
        continue
    facts=dict(part.split('=',1) for part in old.get('dependencies','').split(';') if '=' in part)
    valid=False
    try:
        guard_path=Path(facts['audit_guard'])
        if digest(guard_path)!=facts['audit_guard_sha256']:raise ValueError('audit guard hash')
        guard=json.loads(guard_path.read_text())
        if guard['site_key']!=list(site_key(old)):raise ValueError('audit site key')
        if guard['source']!=old['source'] or guard['source_sha256']!=old['source_sha256']:raise ValueError('audit source')
        if not guard['evidence_files']:raise ValueError('empty audit evidence')
        if any(digest(Path(x['path']))!=x['sha256'] for x in guard['evidence_files']):raise ValueError('audit evidence changed')
        if old['status'] not in ('OPEN','RECHECK_SOURCE','RECHECK_BUILD',guard['proof_status']):raise ValueError('audit status')
        if hashlib.sha256(old['original_evidence'].encode()).hexdigest()!=guard['original_evidence_sha256']:raise ValueError('audit provenance')
        valid=True
    except (KeyError,ValueError,OSError,TypeError):
        pass
    row=dict(old)
    # The ordinary retention loop below alone restores reviewed state and labels build drift.
    row['status']='OPEN';row['build_evidence']=''
    if valid:
        manual_proof_guards[old['id']]=guard
        manual_retained+=1
    else:
        invalid_manual_ids.add(old['id']);row['original_evidence']=''
        row['reason']='Manual audit guard/source/evidence не подтверждены; область OPEN'
        row['dependencies']='manual-audit-revalidation'
        manual_unvalidated+=1
    rows.append([row.get(k,'') for k in cols]);counts[row['family']]+=1
old_sites={rkey:r for r in previous_rows if r['site_kind']!='metadata' and r['status']!='STALE'
           and r['id'] not in invalid_manual_ids for rkey in [site_key(r)]}

# A reviewed signature can annotate a blank lexical signature at the same site.
# Identity includes id/caller/target and exact source hash; never target-wide rebinding.
def lexical_annotation_key(row):
    return tuple(str(row[k]) for k in ('family','site_kind','source','line','column','expression','id','caller','target'))
annotated_sites=collections.defaultdict(list)
for reviewed in old_sites.values():
    if (not reviewed['family'].startswith('MANUAL_AUDIT_') and reviewed['signature']
            and reviewed.get('source_sha256')==digest_cache.get(ROOT/reviewed['source'])
            and prior_hash.get(reviewed['source'])==reviewed['source_sha256']):
        annotated_sites[lexical_annotation_key(reviewed)].append(reviewed)
current_keys=set()
def provenance_values(records):
    record=next((r for r in records if r['family']=='INVENTORY_PROVENANCE'),None)
    return dict(part.split('=',1) for part in record['expression'].split(';') if '=' in part) if record else {}
prior_provenance=provenance_values(previous_rows)
current_tree_hash=hashlib.sha256(chr(10).join(str(p.relative_to(ROOT))+chr(9)+digest_cache[p] for p in paths).encode()).hexdigest()
retained=changed=stale=recheck_build=recheck_source=0
for values in rows:
    row=dict(zip(cols,values));key=site_key(row)
    old=old_sites.get(key)
    if old is None and not row['signature'] and not row['family'].startswith('MANUAL_AUDIT_'):
        matches=annotated_sites.get(lexical_annotation_key(row),[])
        if len(matches)==1:
            old=matches[0]
            values[cols.index('signature')]=old['signature']
            values[cols.index('source_sha256')]=old['source_sha256']
            row=dict(zip(cols,values));key=site_key(row)
    current_keys.add(key)
    if not old or row['site_kind']=='metadata':continue
    unchanged=(row.get('source_sha256')==digest_cache.get(ROOT/row['source'])) if row['family'].startswith('MANUAL_AUDIT_') else (prior_hash.get(row['source'])==digest_cache[ROOT/row['source']])
    if unchanged:
        for field in ('status','original_evidence','reason','dependencies'):
            values[cols.index(field)]=old[field]
        if old['status']!='OPEN':
            same_exe=prior_provenance.get('exe_sha256')==exe_hash
            same_tree=prior_provenance.get('source_tree_sha256')==current_tree_hash
            historical=old.get('build_evidence','')
            if not same_tree:
                values[cols.index('status')]='RECHECK_SOURCE'
                values[cols.index('reason')]='Изменились/неизвестны зависимости снимка; нужна исходная и сборочная перепроверка'
                recheck_source+=1
            elif not same_exe:
                values[cols.index('status')]='RECHECK_BUILD'
                values[cols.index('reason')]='Изменился/неизвестен exe; прежняя сборочная сверка историческая'
                recheck_build+=1
            if same_exe and same_tree:
                values[cols.index('build_evidence')]=historical
            else:
                values[cols.index('build_evidence')]=historical if historical.startswith('historical-only=') else 'historical-only='+historical
            retained+=1
    elif old['status']!='OPEN' or old.get('original_evidence'):
        values[cols.index('reason')]='Исходник изменён; нужна перепроверка; прежний статус='+old['status']
        changed+=1
# A newer inventory provenance cannot resurrect a receipt from an older cut.
for values in rows:
    row=dict(zip(cols,values));guard=manual_proof_guards.get(row['id'])
    if guard is None or row['status']=='OPEN':continue
    proof_tree=guard.get('proof_source_tree_sha256')
    proof_exe=guard.get('proof_exe_sha256')
    if proof_tree==current_tree_hash and proof_exe==exe_hash:continue
    values[cols.index('status')]='RECHECK_SOURCE' if proof_tree!=current_tree_hash else 'RECHECK_BUILD'
    values[cols.index('reason')]='Manual audit receipt относится к иному/неизвестному source tree или exe; нужна перепроверка'
    historical=values[cols.index('build_evidence')]
    if not historical.startswith('historical-only='):values[cols.index('build_evidence')]='historical-only='+historical
# Keep a content-derived historical ID once assigned, even if a later snapshot
# retains only one record at that source location. Current lexical IDs stay intact.
stale_suffix=re.compile(r'(?::HISTORY:[0-9a-f]{64}(?::[1-9][0-9]*)?)?:STALE$')
hashed_stale_bases={stale_suffix.sub('',r['id'])+':STALE' for r in previous_rows
                    if r['status']=='STALE' and re.search(r':HISTORY:[0-9a-f]{64}(?::[1-9][0-9]*)?:STALE$',r['id'])}
for old in previous_rows:
    reviewed=old['status'] not in ('OPEN','STALE') or bool(old.get('original_evidence'))
    if old['site_kind']=='metadata' or not (reviewed or old['status']=='STALE'):continue
    base=dict(old)
    if base['site_kind'].startswith('stale:'):base['site_kind']=base['site_kind'][6:]
    if site_key(base) in current_keys:continue
    old=dict(old);old['status']='STALE';old['id']=stale_suffix.sub('',old['id'])+':STALE'
    old['site_kind']='stale:'+base['site_kind'];old['source_sha256']=old.get('source_sha256') or prior_hash.get(old['source'],'')
    old['reason']='Прежнее проверенное место удалено/перемещено; нужна сверка; не закрывает текущую очередь'
    if old.get('build_evidence') and not old['build_evidence'].startswith('historical-only='):
        old['build_evidence']='historical-only='+old['build_evidence']
    rows.append([old.get(k,'') for k in cols]);stale+=1
# Distinct reviewed snapshots can share the same lexical site, source hash and
# signature. Preserve every historical record; identify collisions by all fields
# after STALE normalization, including the complete evidence and dependencies.
stale_groups=collections.defaultdict(list)
for values in rows:
    if values[cols.index('status')]=='STALE':stale_groups[values[0]].append(values)
stale_id_groups=stale_id_rows=identical_history_multiplicity=0
for base,group in stale_groups.items():
    if len(group)==1 and base not in hashed_stale_bases:continue
    payloads=[json.dumps(list(zip(cols[1:],v[1:])),ensure_ascii=False,separators=(',',':')) for v in group]
    multiplicities=collections.Counter(payloads);occurrences=collections.Counter()
    stale_id_groups+=1;stale_id_rows+=len(group)
    for values,payload in zip(group,payloads):
        suffix=hashlib.sha256(payload.encode()).hexdigest()
        if multiplicities[payload]>1:
            # Equal records have no further semantic identity. Preserve their
            # multiplicity explicitly; the resulting ID multiset is order-stable.
            occurrences[payload]+=1;suffix+=':'+str(occurrences[payload])
            identical_history_multiplicity+=1
        values[0]=base.removesuffix(':STALE')+':HISTORY:'+suffix+':STALE'
id_counts=collections.Counter(v[0] for v in rows)
duplicate_ids=[k for k,n in id_counts.items() if n>1]
if duplicate_ids:raise SystemExit('Duplicate inventory IDs remain: '+', '.join(sorted(duplicate_ids)))
with OUT.open('w',newline='') as f:
    w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow(cols);w.writerows(rows)
summary={'rows':len(rows),'counts':dict(sorted(counts.items())),'unknown_target':dict(sorted(unresolved.items())),'known_target_rows':sum(r[12]!='UNKNOWN' for r in rows),'distinct_literal_or_unique_registration_targets':len({r[12] for r in rows if r[12]!='UNKNOWN'}),'files':len(paths),'ninja_cpp':len(compiled),'source_cpp_absent_ninja':sorted(str(p.relative_to(ROOT)) for p in paths if p.suffix=='.cpp' and str(p.relative_to(ROOT)) not in compiled),'registered_names':len(regs),'registered_addresses':len(set().union(*regs.values())),'exe_sha256':exe_hash,'nm_symbols':len(symbols),'output_sha256':digest(OUT),'script_sha256':digest(Path(__file__))}
summary.update(stale_id_groups=stale_id_groups,stale_id_rows=stale_id_rows,identical_history_multiplicity=identical_history_multiplicity)
summary.update(retained_reviewed=retained,reopened_changed=changed,stale_reviewed=stale,recheck_build=recheck_build,recheck_source=recheck_source)
# Literal data bases are distinct from code/registration targets; neither is verified.
summary.update(known_data_base_rows=sum(r[7]=='NFS_ASM_DATA' and r[12]!='UNKNOWN' for r in rows),distinct_literal_data_bases=len({r[12] for r in rows if r[7]=='NFS_ASM_DATA' and r[12]!='UNKNOWN'}),known_non_data_target_rows=sum(r[7]!='NFS_ASM_DATA' and r[12]!='UNKNOWN' for r in rows))
# Print compact facts, never an unbounded per-target registry.
aggregate=collections.Counter()
for family,n in counts.items():
    key='nfs_code_reference' if family.startswith('nfs_code_') else ('preserve_tokens' if family.startswith(('NFS_KEEP','NFS_PASS','NFS_TAKE','LOCAL_')) else family)
    aggregate[key]+=n
print('Реестр:',OUT)
print('Manual audit сохранено:',manual_retained,'не подтверждено:',manual_unvalidated)
print('Строк:',len(rows),'файлов:',len(paths),'проверенных сохранено:',retained,'переоткрыто:',changed,'STALE:',stale,'RECHECK_BUILD:',recheck_build,'RECHECK_SOURCE:',recheck_source)
print('Семейства:',json.dumps(dict(sorted(aggregate.items())),ensure_ascii=False))
print('Исторические ID: групп',stale_id_groups,'строк',stale_id_rows,'точная повторная кратность',identical_history_multiplicity)
print('SHA256:',digest(OUT))
print('Подписи/ABI, инстанцирования и динамический callgraph этим снятием не проверены.')
