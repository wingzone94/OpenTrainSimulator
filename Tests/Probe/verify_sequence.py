"""Check the actual per-cut UE captures, not playback or benchmark speed."""
import json
import struct
import sys
from pathlib import Path


def verify(root):
    def read(name):
        return json.loads((root/name).read_text(encoding='utf-8-sig'))

    def require(value, message):
        if not value:
            raise ValueError('sequence: '+message)

    require(read('exit.json')['code']==0 and not list(root.glob('*stop.json')), 'abnormal exit')
    report=read('sequence_report.json')
    require(report['test_mode']=='sequence' and report['build_config']=='Shipping', 'build or mode')
    require(report['present_hw_timestamps']>0, 'presentation missing')
    args={k:v for arg in read('command.json') if '=' in arg for k,v in [arg.split('=',1)]}
    view=int(args.get('-OTFilmView',0))
    cuts=[int(p) for p in args.get('-OTFocusList','18747+18819+19091+19483+19946').split('+')]
    frames=[v for v in report['events'] if v['event']=='film']
    require(0<=view<=2 and 1<=len(cuts)<=6, 'invalid camera or cuts')
    require(len(frames)==len(cuts)*96==len(list(root.glob('frame_*.png'))), 'frame count')
    size=report['drawable_width'],report['drawable_height']
    for i,frame in enumerate(frames):
        shot=i//96
        require((frame['frame'],frame['shot'],frame['view'],frame['start'])==(i,shot,view,cuts[shot]),
                f'camera or edit point at frame {i}')
        require(frame['m']>=cuts[shot], f'position at frame {i}')
        if i%96:
            prior=frames[i-1]
            require(frame['tick']-prior['tick']==2 and frame['m']>=prior['m'],
                    f'expected two 60 Hz ticks at frame {i}')
        with (root/f'frame_{i:04d}.png').open('rb') as stream:
            header=stream.read(24)
            stream.seek(-12,2)
            end=stream.read(12)
        require(header[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',header[16:24])==size
                and end==b'\x00\x00\x00\x00IEND\xaeB\x60\x82', f'incomplete picture at frame {i}')
    print('PASS sequence',report['final_service'],'view',view,'frames',len(frames),'size',size)
    return frames


if __name__=='__main__':
    verify(Path(sys.argv[1]))
