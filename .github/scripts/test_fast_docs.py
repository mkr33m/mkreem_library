"""Check reference prefetching and marker validation without judge access."""

from contextlib import chdir
from datetime import datetime, timezone
from importlib.util import find_spec
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import Mock

import fast_docs


class ReferenceTest(unittest.TestCase):
    def test_require_exact_git_markers(self):
        path = Path("foo.test.cpp")
        current = datetime.fromtimestamp(100, timezone.utc)
        marker = Mock(use_git_timestamp=True, old_timestamps={path: current})
        marker.get_current_timestamp.return_value = current
        marker.is_verified.return_value = True
        fast_docs.check_markers(marker, {path})
        for targets in (set(), {path, Path("missing.test.cpp")}, {Path("other.test.cpp")}):
            with self.assertRaises(ValueError):
                fast_docs.check_markers(marker, targets)
        marker.use_git_timestamp = False
        with self.assertRaises(ValueError):
            fast_docs.check_markers(marker, {path})
        marker.use_git_timestamp = True
        marker.is_verified.return_value = False
        with self.assertRaises(ValueError):
            fast_docs.check_markers(marker, {path})
        marker.is_verified.return_value = True
        marker.old_timestamps[path] = datetime.fromtimestamp(101, timezone.utc)
        with self.assertRaises(ValueError):
            fast_docs.check_markers(marker, {path})

    def test_warmup_checks_every_result(self):
        paths = [Path(f"{i}.hpp") for i in range(9)]
        stamp = Mock(return_value=datetime.fromtimestamp(10, timezone.utc))
        fast_docs.warm_cpp(paths, stamp)
        self.assertCountEqual([call.args[0] for call in stamp.call_args_list], paths)
        stamp.return_value = datetime.fromtimestamp(0, timezone.utc)
        with self.assertRaisesRegex(ValueError, "0.hpp"):
            fast_docs.warm_cpp(paths, stamp)
        stamp.side_effect = OSError("cannot read Git history")
        with self.assertRaises(OSError):
            fast_docs.warm_cpp(paths, stamp)

    @unittest.skipUnless(find_spec("onlinejudge_verify"), "requires CI verification-helper")
    def test_cached_python_graph_keeps_local_imports(self):
        from importlab.graph import ImportGraph
        from onlinejudge_verify.languages.list import get

        original = ImportGraph.create
        with TemporaryDirectory() as root, chdir(root):
            source, local = Path("tool.py"), Path("local_tool.py")
            source.write_text("import unittest\nimport local_tool\n")
            local.write_text("import shutil\n")
            fast_docs.warm_python_tools([source])
            self.assertEqual(ImportGraph.create, original)
            dependencies = get(source).list_dependencies(source, basedir=Path.cwd())
            self.assertCountEqual(dependencies, [source.resolve(), local.resolve()])


if __name__ == "__main__":
    unittest.main()
