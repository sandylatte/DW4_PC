"""Divides the tests of a configured Ninja build among several machines (scripts/github_build.ps1 -Part tests -Shard).

    python scripts/test_shard.py BUILD K/N --ninja NINJA --ctest CTEST --targets FILE --tests FILE

Writes what machine K of N builds (names, one line) and which tests it runs (a regular expression for ctest -R).
Every machine works out the same division from the same build files. Together they build every program of the target
`all`, also the ones no test starts, and run every test exactly once; a test runs where all the programs it names are.
"""
import argparse
import json
import os
import re
import subprocess
import sys


def programs(ninja_query):
    """The programs `ninja -t query all` lists as inputs of `all`."""
    inputs = ninja_query.split('outputs:')[0]
    return sorted({word for line in inputs.splitlines() for word in [line.strip().lstrip('| ')] if word.endswith('.exe')})


def object_counts(ninja_query):
    """How many files of its own each program compiles (`ninja -t query A B ...`): the measure of its build time."""
    counts, current = {}, None
    for line in ninja_query.splitlines():
        if line and not line.startswith(' ') and line.endswith(':'):
            current = line[:-1]
            counts[current] = 0
        elif current and line.strip().endswith('.obj'):
            counts[current] += 1
    return counts


def test_lines(text):
    """CTestTestfile.cmake: test -> its lines (command, environment). (ctest itself names no command of a program that is
    not built yet.)"""
    lines = {}
    for line in text.splitlines():
        match = re.match(r'(add_test|set_tests_properties)\((?:\[=*\[)?"?([^\s"\]]+)', line)
        if match and match[1] == 'add_test':
            lines[match[2]] = line
        elif match:
            lines[match[2]] += '\n' + line
    return lines


def programs_of_test(text, build, known):
    """The build's programs the test's lines name."""
    here = os.path.abspath(build).replace('\\', '/').lower() + '/'
    text = re.sub(r'[\\/]+', '/', text).lower()
    return {name for name in known if re.search(re.escape(here + name.lower()) + r'(?![\w.])', text)}


def divide(counts, tests, machines):
    """`counts`: program -> size, `tests`: name -> its programs. Returns (programs, tests) of every machine."""
    # Programs that one test needs together stay together.
    group = {name: name for name in counts}

    def root(name):
        while group[name] != name:
            name = group[name]
        return name

    for needed in tests.values():
        for name in needed:
            group[root(name)] = root(min(needed))
    members = {}
    for name in counts:
        members.setdefault(root(name), []).append(name)
    # The largest first, each to the machine with the least so far.
    result = [([], []) for _ in range(machines)]
    load = [0] * machines
    place = {}
    for names in sorted(members.values(), key=lambda names: (-sum(counts[n] + 1 for n in names), min(names))):
        least = load.index(min(load))
        load[least] += sum(counts[n] + 1 for n in names)
        result[least][0].extend(sorted(names))
        place.update(dict.fromkeys(names, least))
    for name in sorted(tests):
        needed = tests[name]
        result[place[min(needed)] if needed else 0][1].append(name)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('build')
    parser.add_argument('shard')
    for name in ('--ninja', '--ctest', '--targets', '--tests'):
        parser.add_argument(name, required=True)
    options = parser.parse_args()
    match = re.fullmatch(r'([1-9])/([1-9])', options.shard)
    if not match or int(match[1]) > int(match[2]):
        parser.error('the shard is K/N, for example 1/3')
    machine, machines = int(match[1]), int(match[2])

    def output(*command):
        return subprocess.run(command, check=True, capture_output=True, text=True, encoding='utf-8').stdout

    known = programs(output(options.ninja, '-C', options.build, '-t', 'query', 'all').replace('\r', ''))
    counts = object_counts(output(options.ninja, '-C', options.build, '-t', 'query', *known).replace('\r', ''))
    counts = {name: counts[name] for name in known}
    listed = json.loads(output(options.ctest, '--test-dir', options.build, '--show-only=json-v1'))['tests']
    with open(os.path.join(options.build, 'CTestTestfile.cmake'), encoding='utf-8') as file:
        lines = test_lines(file.read())
    tests = {name: programs_of_test(text, options.build, known) for name, text in lines.items()}
    if not known or not tests or sorted(tests) != sorted(test['name'] for test in listed):
        sys.exit('test_shard: no programs, no tests, or ctest knows other tests than CTestTestfile.cmake')
    if sum(not needed for needed in tests.values()) > len(tests) // 10:
        sys.exit('test_shard: too many tests without a program of this build; the division would be wrong')
    divided = divide(counts, tests, machines)
    for number, (names, chosen) in enumerate(divided, 1):
        print(f'machine {number} of {machines}: {len(names)} programs ({sum(counts[n] for n in names)} files), {len(chosen)} tests'
              + (' <- this one' if number == machine else ''))
    names, chosen = divided[machine - 1]
    if not chosen:
        sys.exit('test_shard: nothing to test here; use fewer machines')
    with open(options.targets, 'w', encoding='utf-8', newline='\n') as file:
        file.write(' '.join(names))
    with open(options.tests, 'w', encoding='utf-8', newline='\n') as file:
        file.write('^(' + '|'.join(re.escape(name) for name in chosen) + ')$')


if __name__ == '__main__':
    main()
