# stl game module: explicit translation units.

# algorithms
# Byte-record sorting owns the bounded partition traversal.
target_sources(nfsmw_decomp PRIVATE
    src/game/stl/algorithms/byte_record_sort.cpp
    src/game/stl/algorithms/byte_record_sort_entries.cpp
    src/game/stl/algorithms/boundthunk.cpp
    src/game/stl/algorithms/cdeclfindbyfield4.cpp
    src/game/stl/algorithms/copy.cpp
    src/game/stl/algorithms/copycountedrange.cpp
    src/game/stl/algorithms/copyrangedroptags.cpp
    src/game/stl/algorithms/copywordsbackward.cpp
    src/game/stl/algorithms/fill.cpp
    src/game/stl/algorithms/fillblocks.cpp
    src/game/stl/algorithms/fillblocksthenend.cpp
    src/game/stl/algorithms/fillinsert.cpp
    src/game/stl/algorithms/fillrecordrange.cpp
    src/game/stl/algorithms/fillrecords.cpp
    src/game/stl/algorithms/fillrecordsstl.cpp
    src/game/stl/algorithms/fillshared.cpp
    src/game/stl/algorithms/fillwordsthenend.cpp
    src/game/stl/algorithms/find.cpp
    src/game/stl/algorithms/findif.cpp
    src/game/stl/algorithms/insertionsort.cpp
    src/game/stl/algorithms/insertionsortrecords.cpp
    src/game/stl/algorithms/lowerboundfloat.cpp
    src/game/stl/algorithms/lowerboundstride16.cpp
    src/game/stl/algorithms/mergesort.cpp
    src/game/stl/algorithms/removecopy.cpp
    src/game/stl/algorithms/removecopyif.cpp
    src/game/stl/algorithms/rotate.cpp
    src/game/stl/algorithms/range_rotation_entries.cpp
    src/game/stl/algorithms/rotate3records.cpp
    src/game/stl/algorithms/searchlowerbound8.cpp
    src/game/stl/algorithms/sortedmap.cpp
    src/game/stl/algorithms/sortedmap2.cpp
    src/game/stl/algorithms/sortheld.cpp
    src/game/stl/algorithms/sortpass.cpp
    src/game/stl/algorithms/sortpred.cpp
    src/game/stl/algorithms/sortshapes.cpp
    src/game/stl/algorithms/sortthreewide.cpp
    src/game/stl/algorithms/sortwide.cpp
    src/game/stl/algorithms/sortwithpredicate.cpp
    src/game/stl/algorithms/upperboundbyweight.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/stl/legacy/allocthreefields.cpp
    src/game/stl/legacy/behaviorhelpers.cpp
    src/game/stl/legacy/behaviorhelpers4.cpp
    src/game/stl/legacy/clearrelays.cpp
    src/game/stl/legacy/descendforkey.cpp
    src/game/stl/legacy/elementat.cpp
    src/game/stl/legacy/emptyheads.cpp
    src/game/stl/legacy/erase5f9850.cpp
    src/game/stl/legacy/eraseword.cpp
    src/game/stl/legacy/fastallocate.cpp
    src/game/stl/legacy/fastallocate2.cpp
    src/game/stl/legacy/growmap.cpp
    src/game/stl/legacy/heapshapes.cpp
    src/game/stl/legacy/hintinsertsigned.cpp
    src/game/stl/legacy/hintinsertunsigned.cpp
    src/game/stl/legacy/insert.cpp
    src/game/stl/legacy/insertafter.cpp
    src/game/stl/legacy/insertkey.cpp
    src/game/stl/legacy/insertonewide12.cpp
    src/game/stl/legacy/insertunique.cpp
    src/game/stl/legacy/makeheap.cpp
    src/game/stl/legacy/mapindex.cpp
    src/game/stl/legacy/median.cpp
    src/game/stl/legacy/medianofnine.cpp
    src/game/stl/legacy/medianofnineby.cpp
    src/game/stl/legacy/nodebeforeunless.cpp
    src/game/stl/legacy/orderthreepairs.cpp
    src/game/stl/legacy/partition.cpp
    src/game/stl/legacy/partitionstl.cpp
    src/game/stl/legacy/partitionwide.cpp
    src/game/stl/legacy/popheaprecords.cpp
    src/game/stl/legacy/pushback.cpp
    src/game/stl/legacy/rangeops.cpp
    src/game/stl/legacy/recordscan.cpp
    src/game/stl/legacy/releaserefcountedrange.cpp
    src/game/stl/legacy/removepair.cpp
    src/game/stl/legacy/resize.cpp
    src/game/stl/legacy/resizeinsert.cpp
    src/game/stl/legacy/ringcounts.cpp
    src/game/stl/legacy/ringnodeat.cpp
    src/game/stl/legacy/ringnodes.cpp
    src/game/stl/legacy/ringnodes2.cpp
    src/game/stl/legacy/rings.cpp
    src/game/stl/legacy/rings2.cpp
    src/game/stl/legacy/sizeofrange.cpp
    src/game/stl/legacy/speechhelpers6.cpp
    src/game/stl/legacy/speechhelpers7.cpp
    src/game/stl/legacy/tinyleaves.cpp
    src/game/stl/legacy/tinyleaves2.cpp
    src/game/stl/legacy/unguardedpartition8.cpp
    src/game/stl/legacy/xlen.cpp
    src/game/stl/legacy/xlen6e2c20.cpp
)

# lists
target_sources(nfsmw_decomp PRIVATE
    src/game/stl/lists/intrusivelinks.cpp
    src/game/stl/lists/listincsize.cpp
    src/game/stl/lists/listinit.cpp
    src/game/stl/lists/listnodes.cpp
    src/game/stl/lists/listpush.cpp
    src/game/stl/lists/listrelays.cpp
    src/game/stl/lists/listshapes.cpp
    src/game/stl/lists/relink.cpp
    src/game/stl/lists/slist.cpp
    src/game/stl/lists/slistclear.cpp
    src/game/stl/lists/slistinit.cpp
    src/game/stl/lists/slistinsert.cpp
    src/game/stl/lists/slistiter.cpp
)

# strings
target_sources(nfsmw_decomp PRIVATE
    src/game/stl/strings/stringthrow.cpp
)

# trees
target_sources(nfsmw_decomp PRIVATE
    src/game/stl/trees/statictrees.cpp
    src/game/stl/trees/treecopyvalue.cpp
    src/game/stl/trees/treeinst.cpp
    src/game/stl/trees/treeops.cpp
)

# vectors
target_sources(nfsmw_decomp PRIVATE
    src/game/stl/vectors/releasevectorstorage.cpp
    src/game/stl/vectors/vector.cpp
    src/game/stl/vectors/vector16insert.cpp
    src/game/stl/vectors/vectorassign.cpp
    src/game/stl/vectors/vectorbuy.cpp
    src/game/stl/vectors/vectorbuywide.cpp
    src/game/stl/vectors/vectorerase.cpp
    src/game/stl/vectors/vectorfree.cpp
    src/game/stl/vectors/vectorinsert.cpp
    src/game/stl/vectors/vectorinsert12.cpp
    src/game/stl/vectors/vectorinsert32.cpp
    src/game/stl/vectors/vectorinsert44.cpp
    src/game/stl/vectors/vectorinsert6e36f0.cpp
    src/game/stl/vectors/vectorinsertfast.cpp
    src/game/stl/vectors/vectorinsertrecords.cpp
    src/game/stl/vectors/vectorinsertshared.cpp
    src/game/stl/vectors/vectorinsertwide.cpp
    src/game/stl/vectors/vectorops.cpp
    src/game/stl/vectors/vectorpushwide.cpp
    src/game/stl/vectors/vectorreserve.cpp
    src/game/stl/vectors/vectorreserve12.cpp
    src/game/stl/vectors/vectorreserve2.cpp
    src/game/stl/vectors/vectorreserve44.cpp
    src/game/stl/vectors/vectorreserve8.cpp
    src/game/stl/vectors/vectorreservewide.cpp
    src/game/stl/vectors/vectorreservewide2.cpp
    src/game/stl/vectors/vectorshapes.cpp
    src/game/stl/vectors/vectorucopy.cpp
)

# Byte record exchange and selection for small runs.
target_sources(nfsmw_decomp PRIVATE
    src/game/stl/algorithms/byte_record_operations.cpp
    src/game/stl/algorithms/byte_record_operations_entries.cpp
)

list(APPEND nfs_data_sources
    src/game/stl/original_data/rdata.cpp
)
