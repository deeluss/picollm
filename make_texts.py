"""Build the PICOT AppVar (all longer app text) from ce/texts/texts_src.c.

python make_texts.py   -> ce/src/texts.h, out/texts.bin, out/PICOT.8xv
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
subprocess.run(['cmd', '/c', os.path.join(HERE, 'host', 'build_texts.bat')], check=True)
subprocess.run([os.path.join(HERE, 'host', 'mktexts.exe')], cwd=os.path.join(HERE, 'host'), check=True)
subprocess.run([r"C:\CEdev\bin\convbin.exe", '-j', 'bin', '-k', '8xv', '-r', '-n', 'PICOT',
                '-i', os.path.join(HERE, 'out', 'texts.bin'), '-o', os.path.join(HERE, 'out', 'PICOT.8xv')],
               check=True, capture_output=True)
print("wrote out/PICOT.8xv,", os.path.getsize(os.path.join(HERE, 'out', 'texts.bin')), "bytes")
