"""Mirror the current left-roll controller, keeping physical wiring and ADC polarity.

Only LF/RF, LB/RB roles and the action identity are swapped. Physical leg indices
and HEAD_SIGN are kept; bodyShift then uses each destination leg's own CENTER
and ADC sign. The output is also checked by the static audit.
"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent.parent

def mirror_left_roll(source: str) -> str:
    sides = {'LF': 'RF', 'RF': 'LF', 'LB': 'RB', 'RB': 'LB'}
    result = re.sub(r'LF|RF|LB|RB', lambda m: sides[m[0]], source)
    lower = {'lf': 'rf', 'rf': 'lf', 'lb': 'rb', 'rb': 'lb'}
    result = re.sub(r'\b(lf|rf|lb|rb)(?=Ok\b|Delay\b|\b)',
                    lambda m: lower[m[0]], result)
    result = result.replace('RollLeftAction', 'RollRightAction')
    result = result.replace('ActionType::RollLeft', 'ActionType::RollRight')
    result = result.replace('左翻滚', '右翻滚').replace('roll left', 'roll right')
    # Indices describe real physical legs, not mirrored motion roles.
    for index, leg in enumerate(('LF', 'RF', 'LB', 'RB')):
        result, count = re.subn(rf'const int LEG_{leg} = [0-3];',
                                f'const int LEG_{leg} = {index};', result)
        assert count == 1
    result = result.replace('数组RF/LF/RB/LB', '数组LF/RF/LB/RB')
    result = result.replace('RF=0 LF=1 RB=2 LB=3', 'LF=0 RF=1 LB=2 RB=3')
    # Current per-leg body directions are pairwise symmetric; no extra sign flip.
    assert 'ROLL1_DIR[4] = {BODY_HEAD, BODY_HEAD, BODY_TAIL, BODY_TAIL};' in source
    assert 'HEAD_SIGN[4] = {+1, -1, +1, -1};' in result
    return '// 当前左翻滚的完整左右镜像；由 tools/mirror_right_roll.py 生成。\n' + result

if __name__ == '__main__':
    source = (ROOT/'src/actions/RollLeftAction.h').read_text(encoding='utf-8')
    (ROOT/'src/actions/RollRightAction.h').write_text(mirror_left_roll(source),
                                                    encoding='utf-8', newline='\n')
    print('Mirrored left roll to right roll; physical indices, CENTER and HEAD_SIGN preserved')
