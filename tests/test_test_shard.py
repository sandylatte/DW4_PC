"""How the tests are divided among GitHub's machines (scripts/test_shard.py)."""
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'scripts'))
import test_shard  # noqa: E402


class Division(unittest.TestCase):
    counts = {'game.exe': 90, 'a_tests.exe': 10, 'b_tests.exe': 9, 'c_tests.exe': 8, 'tool.exe': 1, 'd_tests.exe': 1}
    tests = {'a': {'a_tests.exe'}, 'a_more': {'a_tests.exe'}, 'b': {'b_tests.exe'}, 'c': {'c_tests.exe', 'tool.exe'},
             'd': {'d_tests.exe'}, 'pads': {'game.exe'}, 'files_only': set()}

    def test_everything_once(self):
        for machines in range(1, 5):
            parts = test_shard.divide(self.counts, self.tests, machines)
            self.assertEqual(len(parts), machines)
            self.assertEqual(sorted(name for names, _ in parts for name in names), sorted(self.counts))
            self.assertEqual(sorted(name for _, chosen in parts for name in chosen), sorted(self.tests))
            for names, chosen in parts:
                for name in chosen:
                    self.assertLessEqual(self.tests[name], set(names), 'a test runs where its programs are')

    def test_the_large_program_stands_alone(self):
        parts = test_shard.divide(self.counts, self.tests, 3)
        self.assertEqual(next(names for names, _ in parts if 'game.exe' in names), ['game.exe'])

    def test_reads_ninja(self):
        self.assertEqual(test_shard.programs('all:\n  input: phony\n    a.lib\n    b_tests.exe\n    | c.exe\n  outputs:\n    x.exe\n'), ['b_tests.exe', 'c.exe'])
        text = 'a.exe:\n  input: LINK\n    x/a.cpp.obj\n    x/b.cpp.obj\n    | dw4.lib\n  outputs:\n    all\nb.exe:\n  input: LINK\n    b.cpp.obj\n'
        self.assertEqual(test_shard.object_counts(text), {'a.exe': 2, 'b.exe': 1})

    def test_finds_programs(self):
        build = os.path.abspath('some build')
        here = build.replace('\\', '/')
        text = ('add_test([=[pads]=] "C:/x/cmake.exe" "-DEXE=' + here + '/game.exe" "-P" "x.cmake")\n'
                'set_tests_properties([=[pads]=] PROPERTIES  ENVIRONMENT "TOOL=' + here + '/tool.exe" WORKING_DIRECTORY "x")\n'
                'add_test(plain "' + here + '/other.exe")\nsubdirs("_deps")\n')
        lines = test_shard.test_lines(text)
        self.assertEqual(sorted(lines), ['pads', 'plain'])
        known = ['game.exe', 'tool.exe', 'other.exe']
        self.assertEqual(test_shard.programs_of_test(lines['pads'], build, known), {'game.exe', 'tool.exe'})
        self.assertEqual(test_shard.programs_of_test(lines['plain'], build, known), {'other.exe'})


if __name__ == '__main__':
    unittest.main()
