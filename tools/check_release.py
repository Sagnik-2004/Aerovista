#!/usr/bin/env python3
"""Audit the source package without network access or external Python packages."""
from pathlib import Path
import argparse,re,subprocess,sys
from urllib.parse import unquote
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--strict-tree',action='store_true',help='Reject generated output and raw authoring archives in the release tree');a=p.parse_args();errors=[]
 result=subprocess.run([sys.executable,str(ROOT/'tools/check_assets.py')],cwd=ROOT)
 if result.returncode:errors.append('Bundled asset integrity failed')
 required=['LICENSE','README.md','THIRD_PARTY_NOTICES.md','.gitignore','.gitattributes','.github/workflows/ci.yml','docs/benchmarking.md','docs/performance.md','assets/licenses/SUPPLIED_ASSETS.md']
 for name in required:
  if not (ROOT/name).is_file():errors.append('Missing '+name)
 docs=[ROOT/'README.md',ROOT/'THIRD_PARTY_NOTICES.md',ROOT/'BUILD_STATUS.md',ROOT/'tools/README.md']+list((ROOT/'docs').rglob('*.md'))+list((ROOT/'assets/licenses').glob('*.md'))
 for file in docs:
  if not file.exists():continue
  for target in re.findall(r'\]\(([^)]+)\)',file.read_text()):
   target=target.strip('<>').split(' ',1)[0]
   if target.startswith(('http:','https:','mailto:','#')):continue
   target=unquote(target.split('#',1)[0])
   if target and not(file.parent/target).exists():errors.append(str(file.relative_to(ROOT))+': broken link '+target)
 ignored={'.git','.agents','.codex','.aws','.idea','.vscode'};size=0;largest=(0,'');files=0
 for file in ROOT.rglob('*'):
  rel=file.relative_to(ROOT)
  if any(part in ignored or part.startswith(('build','benchmark-results'))for part in rel.parts):continue
  if not file.is_file():continue
  if '__pycache__'in rel.parts:
   if a.strict_tree:errors.append('Generated cache '+str(rel))
   continue
  n=file.stat().st_size;size+=n;files+=1;largest=max(largest,(n,str(rel)))
  if n>=50*1024*1024:errors.append('File exceeds the 50 MiB repository warning threshold: '+str(rel))
  if n<256 and file.read_bytes().startswith(b'version https://git-lfs.github.com/spec/v1'):errors.append('Runtime cannot depend on an LFS pointer: '+str(rel))
 if a.strict_tree:
  for file in ROOT.iterdir():
   if file.name.startswith(('build','benchmark-results'))or file.name in {'logs','captures','imgui.ini'}or file.suffix=='.zip' or file.name=='airbus_beluga.glb':errors.append('Generated/authoring output in source tree: '+file.name)
 for message in errors:print('FAIL:',message,file=sys.stderr)
 print(('FAIL'if errors else'PASS')+f': release audit; {files} files, {size/1048576:.2f} MiB; largest {largest[1]} ({largest[0]/1048576:.2f} MiB)')
 return bool(errors)
if __name__=='__main__':raise SystemExit(main())
