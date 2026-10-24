#!/usr/bin/env python3
"""原文件token指纹验证。只做明确允许的接口/打印/旧会话字段转换，不放宽运动表达式。"""
from pathlib import Path
import re,json,hashlib
import sys
ROOT=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(ROOT/'tools'))
from mirror_right_roll import mirror_left_roll
DATA=json.loads((ROOT/'tests/motion_fingerprints.json').read_text(encoding='utf-8'))
FIXED=json.loads((ROOT/'tests/fixed_direction_changes.json').read_text(encoding='utf-8'))
ALLOWED={("src/actions/FrontRollAction.h","freezeActionDirections"),
         ("src/actions/FrontRollAction.h","actionConfigurationValid")}
OVERRIDES={(item['file'],item['function']):item for item in FIXED['functions']}
assert set(OVERRIDES)==ALLOWED, 'Only explicitly recorded direction/control functions may differ'
RIGHT_FILE='src/actions/RollRightAction.h'
left_source=(ROOT/'src/actions/RollLeftAction.h').read_text(encoding='utf-8')
right_source=(ROOT/RIGHT_FILE).read_text(encoding='utf-8')
MIRROR_REFERENCE=json.loads((ROOT/'tests/roll_mirror_reference.json').read_text(encoding='utf-8'))
assert hashlib.sha256(left_source.encode()).hexdigest()==MIRROR_REFERENCE['current_left_sha256'], 'Current user left-roll source must remain unchanged'
for filename, digest in MIRROR_REFERENCE['unchanged_action_sha256'].items():
 assert hashlib.sha256((ROOT/'src/actions'/filename).read_bytes()).hexdigest()==digest, filename+' changed from the current user snapshot'
USER_DEFAULTS={(item['file'],item['name']):item for item in MIRROR_REFERENCE['current_user_defaults']}
assert right_source==mirror_left_roll(left_source), 'Right roll must be the complete exact mirror of current left roll'
def masked(s):
 return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',lambda m:''.join('\n' if c=='\n' else ' ' for c in m[0]),s,flags=re.S)
def tokens(code):
 code=code.replace("ActionPolicy::HOLD_MID_PWM","120").replace("ActionPolicy::HOLD_LOW_PWM","60")
 code=re.sub(r'//[^\n]*|/\*.*?\*/','',code,flags=re.S).replace('Serial.','Console.')
 code=re.sub(r'\b(?:actionAfterResetRequested|walkAfterResetRequested|turnAfterResetRequested|userSessionActive|holdBrakeDuringWindow)\s*=\s*(?:false|true);','',code)
 code=re.sub(r'digitalWrite\(SLEEP_PIN,\s*HIGH\);\s*delay\(2\);','hw.motor.wake();',code)
 code=re.sub(r'digitalWrite\(SLEEP_PIN,\s*HIGH\);','hw.motor.wake();',code)
 raw=re.findall(r'"(?:\\.|[^"\\])*"|\w+|[^\s]',code)
 out=[]
 for token in raw:
  if token.startswith('"') and out and out[-1].startswith('"'):out[-1]=out[-1][:-1]+token[1:]
  else:out.append(token)
 return out
def function(code,name):
 mask=masked(code)
 match=re.search(r'^[ \t]*(?:(?:static|inline)[ \t]+)?[\w][\w:*&<> \t]*?[ \t*]'+re.escape(name)+r'[ \t]*\([^;{}]*\)[ \t\r\n]*\{',mask,re.M)
 assert match, name+' missing'
 i=mask.index('{',match.start());depth=1;i+=1
 while depth:
  if mask[i]=='{':depth+=1
  elif mask[i]=='}':depth-=1
  i+=1
 return code[match.start():i]
policy=(ROOT/"src/app/ActionPolicy.h").read_text(encoding='utf-8')
assert re.search(r"HOLD_MID_PWM\s*=\s*120",policy) and re.search(r"HOLD_LOW_PWM\s*=\s*60",policy)
for item in DATA['functions']:
 if item['file']==RIGHT_FILE:continue # Entire right header is checked above, including every expression.
 code=(ROOT/item['file']).read_text(encoding='utf-8');digest=hashlib.sha256(json.dumps(tokens(function(code,item['function'])),ensure_ascii=False).encode()).hexdigest()
 override=OVERRIDES.get((item['file'],item['function']))
 if override:
  assert override['original_token_sha256']==item['token_sha256']
 assert digest==(override['fixed_token_sha256'] if override else item['token_sha256']),item['file']+':'+item['function']+' differs from approved code'
for item in DATA['declarations']:
 if item['file']==RIGHT_FILE:continue # Mirrored defaults must match the corresponding LEFT roles exactly.
 code=(ROOT/item['file']).read_text(encoding='utf-8');pattern=r'(?:const )?[\w:*<>]+\s+'+re.escape(item['name'])+r'\s*(?:\[[^=;]*\])?\s*=\s*(?:\{[^;]*\}|[^;]*);'
 current_default=USER_DEFAULTS.get((item['file'],item['name']))
 if current_default:assert item['tokens']==current_default['original_tokens']
 expected=current_default['current_tokens'] if current_default else item['tokens']
 assert any(tokens(m.group())==expected for m in re.finditer(pattern,code)),item['file']+':'+item['name']+' default changed'
for path in (ROOT/'src/actions').glob('*.h'):
 code=masked(path.read_text(encoding='utf-8'))
 for forbidden in ('beginReset','startHoming','startCenterHold','analogRead','digitalWrite','ledcWrite','delay'):
  assert not re.search(r'\b'+forbidden+r'\s*\(',code),str(path)+': '+forbidden
for path in (ROOT/'src').rglob('*.h'):
 code=masked(path.read_text(encoding='utf-8'))
 assert not re.search(r'\b(?:learnedAdcResponseSign|homeDirectionConfirmed|directionBrakeTicks)\b',code),str(path)+': runtime learning remains'
assert 'if (!s.motionAllowed' in (ROOT/'src/hardware/AdcRingFilter.h').read_text(encoding='utf-8')
original_functions=sum(item['file']!=RIGHT_FILE for item in DATA['functions'])-len(ALLOWED)
original_defaults=sum(item['file']!=RIGHT_FILE for item in DATA['declarations'])
print(f"PASS: {original_functions} unchanged original functions, {len(ALLOWED)} approved fixed-direction functions, {original_defaults-len(USER_DEFAULTS)} original defaults outside right roll plus {len(USER_DEFAULTS)} existing user defaults; all other action files unchanged; entire right-roll header exactly mirrors left roll; no runtime learning")
