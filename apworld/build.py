"""Packs quantum_conundrum.apworld. python build.py [target folder]"""
import os,sys,zipfile
import subprocess
here=os.path.dirname(os.path.abspath(__file__));out=os.path.join(sys.argv[1] if len(sys.argv)>1 else here,'quantum_conundrum.apworld')
subprocess.run([sys.executable,here+'/tools/make_table.py'],check=True)
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as z:
    for f in sorted(os.listdir(here+'/quantum_conundrum')):
        if f.endswith(('.py','.json','.md','.png')): z.write(f'{here}/quantum_conundrum/{f}','quantum_conundrum/'+f)
print(out)
