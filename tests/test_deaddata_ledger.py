"""The unproven ledger exports only retained objects, in address order."""

import csv
import hashlib
import json
from types import SimpleNamespace
import tempfile
import unittest
from pathlib import Path

from nfsre.deaddata import Obj, Verdict, write_unproven_ledger, verified_read_points


class UnprovenLedgerTest(unittest.TestCase):
    def test_retained_objects_only_and_verdict_is_unchanged(self):
        objs = [Obj("data", 0x00900020, 12, Path("data.cpp")),
                Obj("data", 0x00900000, 4, Path("data.cpp")),
                Obj("rdata", 0x00890000, 8, Path("rdata.cpp")),
                Obj("rdata", 0x00890010, 16, Path("rdata.cpp"))]
        verdict = Verdict({0x00890000}, {0x00900000: "прочтено"},
                          [0x00900020, 0x00890010], [], [])
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "unproven.tsv"
            self.assertEqual(write_unproven_ledger(path, verdict, objs), 2)
            with path.open() as stream:
                rows = list(csv.DictReader(stream, delimiter="\t"))
        self.assertEqual([(r["address"], r["size"], r["section"])
                          for r in rows],
                         [("0x00890010", "16", "rdata"),
                          ("0x00900020", "12", "data")])
        self.assertTrue(all("объект сохранён" in r["reason"] for r in rows))
        self.assertEqual(verdict.unproven, [0x00900020, 0x00890010])
        self.assertEqual(verdict.live, {0x00890000})
        self.assertEqual(verdict.dead, {0x00900000: "прочтено"})

    def test_empty_ledger_still_has_header(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "empty.tsv"
            self.assertEqual(write_unproven_ledger(
                path, Verdict(set(), {}, [], [], []), []), 0)
            self.assertEqual(path.read_text(),
                             "address\tsize\tsection\treason\n")


class VerifiedReadPointTest(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        root = Path(self.folder.name)
        self.paths = [root / n for n in ("exe", "view", "library")]
        for p in self.paths:
            p.write_bytes(p.name.encode())
        self.registry = root / "proof.json"
        self.original = SimpleNamespace(
            sha256="original", read=lambda address, size: b"abcd"[:size])
        self.obj = Obj("data", 0x8F1554, 4, Path("data.cpp"))
        self.neighbor = Obj("data", 0x8F1558, 4, Path("data.cpp"))
        self.objs = [self.obj, self.neighbor]
        self.names = {0x4E42A0}
        self.wanted = {0x8F1550}
        self.proof = {
            "version": 1,
            "sha256": {"original": "original", **{
                k: hashlib.sha256(p.read_bytes()).hexdigest()
                for k, p in zip(("built", "view", "library"), self.paths)}},
            "reads": [{"owner": "0x008F1554", "point": "0x008F1554",
                       "width": 4, "size": 4, "section": "data",
                       "reader": "0x004E42A0", "base": "0x008F1550",
                       "owner_sha256": hashlib.sha256(b"abcd").hexdigest()}]}

    def check(self):
        self.registry.write_text(json.dumps(self.proof))
        return verified_read_points(self.original, self.objs, self.names,
                                    self.wanted, *self.paths, self.registry)

    def test_exact_snapshot_only_promotes_proved_point(self):
        self.assertEqual(self.check()[0], {0x8F1554})
        self.assertNotIn(self.neighbor.addr, self.check()[0])
        self.assertEqual(self.wanted, {0x8F1550})

    def test_every_binary_input_change_rejects_snapshot(self):
        for p in self.paths:
            with self.subTest(input=p.name):
                before = p.read_bytes()
                p.write_bytes(before + b"changed")
                points, status = self.check()
                self.assertEqual(points, set())
                self.assertIn("не применены", status)
                p.write_bytes(before)
        self.original.sha256 = "different"
        self.assertEqual(self.check()[0], set())

    def test_missing_reader_or_base_rejects_snapshot(self):
        self.names.clear()
        self.assertEqual(self.check()[0], set())
        self.names.add(0x4E42A0)
        self.wanted.clear()
        self.assertEqual(self.check()[0], set())

    def test_changed_owner_bytes_bounds_and_crossing_neighbor_reject(self):
        self.obj.size = 8
        self.assertEqual(self.check()[0], set())
        self.obj.size = 4
        self.proof["reads"][0]["point"] = "0x008F1555"
        self.assertEqual(self.check()[0], set())
        self.proof["reads"][0]["point"] = "0x008F1554"
        self.original.read = lambda address, size: b"wxyz"
        self.assertEqual(self.check()[0], set())

    def test_overlapping_owner_and_partial_registry_reject_all(self):
        self.objs.append(Obj("data", 0x8F1555, 1, Path("alias.cpp")))
        self.assertEqual(self.check()[0], set())
        self.objs.pop()
        self.proof["reads"].append(dict(self.proof["reads"][0]))
        self.assertEqual(self.check()[0], set())

    def test_missing_registry_fails_closed(self):
        self.assertEqual(verified_read_points(
            self.original, self.objs, self.names, self.wanted,
            *self.paths, self.registry)[0], set())


if __name__ == "__main__":
    unittest.main()
