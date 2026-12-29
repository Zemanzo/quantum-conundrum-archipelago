"""Send commands to the prototype mod: python qc.py "get TryPlayerController CurrentDimension" ..."""
import os,socket,sys
def run(cmds,timeout=25):
    s=socket.create_connection(('127.0.0.1',int(os.environ.get('QCAP_PORT','38201'))),timeout);out=[];f=s.makefile('r',encoding='latin1')
    for c in cmds:
        s.sendall((c+'\n').encode());r=[]
        for l in f:
            if l=='.\n':break
            r.append(l.rstrip('\n'))
        out.append('\n'.join(r))
    s.close();return out
if __name__=='__main__':
    for c,r in zip(sys.argv[1:],run(sys.argv[1:])): print('>',c);print(r)
