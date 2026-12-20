"""Reject UE4 material fallbacks even when the cook commandlet returned 0."""
import argparse
import json
import re
from pathlib import Path

_FAILURE = re.compile(
    r'failed to compile (?:material|shader)|default material will be used|'
    r"(?:doesn.t have a valid|invalid) shadermap|shadermap pointer is null|"
    r'log(?:material|shadercompilers|shaders): error:|'
    r'arithmetic between types \w+ and \w+ (?:are|is) undefined', re.I)

def inspect(text):
    summary=re.findall(r'Success - 0 error\(s\), (\d+) warning\(s\)',text)
    errors=[{'line':number,'match':bad.group(0)}
            for number,line in enumerate(text.splitlines(),1) if (bad:=_FAILURE.search(line))]
    return {'status':'PASS' if summary and not errors else 'FAIL',
            'warnings':int(summary[-1]) if summary else None,
            'shader_errors':errors}

def verify(directory,write=True):
    log=directory/'cook.log'
    result=inspect(log.read_text(errors='replace') if log.is_file() else '')
    if write:
        (directory/'cook_review.json').write_text(json.dumps(result,indent=2)+'\n')
    print('Cook material verification',directory.name,result['status'],
          'warnings',result['warnings'],'shader errors',len(result['shader_errors']))
    return result['status']=='PASS'

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory',type=Path)
    parser.add_argument('--record',action='store_true')
    opt=parser.parse_args()
    raise SystemExit(0 if verify(opt.directory,opt.record) else 74)
