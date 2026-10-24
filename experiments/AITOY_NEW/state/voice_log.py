import pathlib
import runpy
import sys

tools = pathlib.Path(__file__).resolve().parents[1] / 'tools'
sys.path.insert(0, str(tools))
log = pathlib.Path(__file__).with_name('voice-v032-live2.log')


class Tee:
    def __init__(self, path):
        self.file = open(path, 'a', encoding='utf-8', buffering=1)

    def write(self, text):
        sys.__stdout__.write(text)
        self.file.write(text)

    def flush(self):
        sys.__stdout__.flush()
        self.file.flush()


sys.stdout = Tee(log)
sys.argv = ['voice_monitor.py'] + sys.argv[1:]
runpy.run_path(str(tools / 'voice_monitor.py'), run_name='__main__')
