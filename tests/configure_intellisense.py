"""Tool to generate a compile_commands.json file for host IntelliSense in VSCode"""
import json
import os
from pathlib import Path
import shutil

root = Path(__file__).resolve().parent.parent
compiler = shutil.which(os.environ.get('CXX', 'c++'))
if not compiler:
    raise SystemExit('C++ compiler not found; install Command Line Tools or set CXX.')
sources = [
    'simulator/engine.cpp', 'simulator/test/test_engine.cpp',
    'indicator/state_machine.cpp', 'indicator/lighting.cpp',
    'indicator/test/test_indicator.cpp', 'tests/test_system.cpp',
    'shared/engine_can.cpp', 'shared/uart/uart_can.cpp',
]
commands = []
for source in sources:
    args = [compiler, '-std=c++17', '-Wall', '-Wextra']
    if source in ('tests/test_system.cpp', 'shared/uart/uart_can.cpp'):
        args += ['-I' + str(root / 'tests/fakes')]
    args += ['-c', str(root / source)]
    commands.append({'directory': str(root), 'file': str(root / source), 'arguments': args})
(root / 'compile_commands.json').write_text(json.dumps(commands, indent=2) + '\n')
print('Updated host IntelliSense compile commands.')
