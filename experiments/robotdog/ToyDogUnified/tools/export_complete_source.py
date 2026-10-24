"""Export current complete text sources, excluding credentials and recursive codebooks."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent.parent
TYPES = {'.h':'cpp','.cpp':'cpp','.ino':'cpp','.py':'python','.sh':'bash',
         '.ps1':'powershell','.html':'html','.md':'markdown','.json':'json',
         '.cjs':'javascript','.txt':'text','.csv':'text'}

if __name__ == '__main__':
    output = ['# 当前完整工程源码与文件内容\n\n'
              '2026-10-11 独立定时版。真正编译源在工程目录 src；复位按实际ADC就近归中，'
              '四个基础步态保持；其余八动作各腿独立时间/PWM，执行不读取ADC、不纠偏、不等待；原驱动和实际归中保持，右翻镜像左翻。'
              '现场 LocalSecrets.h 不导出。测试 reference_kernel.h 及原动作'
              '指纹是未参与固件编译的历史参考，保留旧学习代码仅用于差分对照。\n\n']
    for file in sorted(ROOT.rglob('*')):
        if not file.is_file() or file.suffix.lower() not in TYPES:
            continue
        relative = file.relative_to(ROOT)
        if file.name in ('LocalSecrets.h','COMPLETE_SOURCE.md') or any(
            part in ('build','.git','__pycache__') for part in relative.parts):
            continue
        content = file.read_text(encoding='utf-8')
        runs = re.findall(r'`+',content)
        fence = '`' * max(4, max((len(run)+1 for run in runs),default=4))
        output.append(f'## {relative.as_posix()}\n\n{fence}{TYPES[file.suffix.lower()]}\n'
                      + content.rstrip() + '\n' + fence + '\n\n')
    book = ''.join(output)
    (ROOT/'docs/COMPLETE_SOURCE.md').write_text(book,encoding='utf-8',newline='\n')
    (ROOT.parent.parent/'ToyDogUnified_COMPLETE_SOURCE.md').write_text(book,encoding='utf-8',newline='\n')
    print('Exported complete source copies; LocalSecrets excluded')
