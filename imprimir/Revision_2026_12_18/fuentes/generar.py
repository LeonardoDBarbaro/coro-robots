from pathlib import Path
import subprocess,sys,shutil
src=Path(__file__).resolve().parent
out=Path.cwd()/'generado'
out.mkdir(exist_ok=True)
shutil.copyfile(src/'cuerpo.stl',out/'cuerpo.stl')
for paso in ['Espresso_v2','guias','afrogatto','cuellos','imanes','verificar']:
 subprocess.run([sys.executable,'-B',src/(paso+'.py')],cwd=out,check=True)
