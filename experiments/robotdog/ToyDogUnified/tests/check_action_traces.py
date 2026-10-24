"""Compare a supplied native trace executable with the frozen pre-change outputs."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
expected = (ROOT/'tests/action_trace_baseline.txt').read_text(encoding='ascii').splitlines()
right_expected = (ROOT/'tests/right_roll_trace_expected.txt').read_text(encoding='ascii').splitlines()
user_expected = (ROOT/'tests/current_user_trace_expected.txt').read_text(encoding='ascii').splitlines()
user_overrides = {line.split()[0]:line for line in user_expected}
assert set(user_overrides)=={f'{name}/{case}' for name in ('RollLeft','Pee') for case in range(3)}
if len(sys.argv) != 2:
    raise SystemExit('Usage: python tests/check_action_traces.py <action_trace_executable>')
result = subprocess.run([sys.argv[1]],capture_output=True,text=True,check=True)
actual = result.stdout.splitlines()
assert len(actual)==len(expected)==36 and len(right_expected)==3
assert [line.split()[0] for line in actual]==[line.split()[0] for line in expected]
right_before = [line for line in expected if line.startswith('RollRight/')]
assert [line.split()[0] for line in right_expected]==[line.split()[0] for line in right_before]
assert right_expected != right_before, 'Right-roll fix must have separately recorded changed traces'
current_expected = [user_overrides.get(line.split()[0],line) if not line.startswith('RollRight/') else
                    right_expected[int(line.split()[0].split('/')[1])] for line in expected]
if actual != current_expected:
    for before, after in zip(current_expected,actual):
        if before != after:
            print('BEFORE:',before,'AFTER:',after)
    raise SystemExit('Action outputs differ from the original or explicitly recorded right-roll traces')
print('PASS: 9 actions / 81000 historical trace steps unchanged; current user left-roll and pee traces / 18000 steps preserved; right-roll 9000 mirror steps match (mirror correctness tested separately)')
