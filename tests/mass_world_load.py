"""Loopback-only distributed field benchmark. Build tests/build-mass-world.cmd first."""
import argparse
import asyncio
import json
import math
import os
from pathlib import Path
import re
import socket
import struct
import subprocess
import time
import psutil

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT/'build/mass128'
PORT = 33092
clock = time.perf_counter


def sample(process):
    times = process.cpu_times()
    return clock(), times.user + times.system, process.memory_info().rss


def interval(start, end):
    elapsed = end[0]-start[0]
    return dict(seconds=round(elapsed, 3), cpu_cores=round((end[1]-start[1])/elapsed, 3),
                end_rss_mib=round(end[2]/2**20, 1))


async def exercise(process, count, rounds):
    clients = []
    latencies = []
    seen = set()
    async def receive(reader, token=0, owner=None):
        while True:
            size, kind = await reader.readexactly(2)
            if size < 2 or kind == 9:
                raise ValueError('invalid packet or login denied')
            data = await reader.readexactly(size-2)
            if kind == 1 and not token:
                actor, x, y, region = struct.unpack_from('<ihhB',data)
                if region != 2:
                    raise ValueError('not on field')
                return actor, x, y
            if kind == 3:
                actor, = struct.unpack_from('<i',data)
                if 10000 <= actor < 210000:
                    seen.add(actor)
            if kind == 2 and token:
                actor, x, y, region, echo = struct.unpack('<ihhBI',data)
                if owner == actor and token == echo and region == 2:
                    return actor, x, y

    async def login(index):
        r,w = await asyncio.open_connection('127.0.0.1',PORT)
        w.write(struct.pack('<BBB48siBBBB',59,5,6,f'Mass{index}'.encode(),920000000+index,0,0,0,0))
        actor,x,y = await receive(r)
        if (x,y)!=(25+index%40*50,40+index//40*80):
            raise ValueError('unexpected spawn')
        clients.append((r,w,actor,x,y))

    async def move(index, peer, epoch):
        r,w,actor,x,y = peer
        for step in range(rounds):
            await asyncio.sleep(max(0,epoch+step*.5+.5*index/count-clock()))
            start = clock()
            w.write(struct.pack('<BBBI',7,6,3 if step%16<4 or step%16>=12 else 2,step+1))
            _,nx,ny = await receive(r,step+1,actor)
            offset = 4-abs((step+5)%16-8)
            if (nx,ny)!=(x+offset,y):
                raise ValueError('unexpected movement')
            latencies.append((clock()-start)*1000)

    start = sample(process)
    await asyncio.sleep(3)
    idle = sample(process)
    for base in range(0,count,25):
        await asyncio.gather(*(login(i) for i in range(base,min(count,base+25))))
    if len({c[2] for c in clients})!=count:
        raise ValueError('duplicate session')
    active = sample(process)
    await asyncio.gather(*(move(i,p,active[0]) for i,p in enumerate(clients)))
    end = sample(process)
    # Half-close sends first and consume any queued server notifications through EOF.
    async def disconnect(peer):
        r,w,*_ = peer
        w.get_extra_info('socket').shutdown(socket.SHUT_WR)
        while await r.read(65536):
            pass
        w.close()
        await w.wait_closed()
    await asyncio.gather(*(disconnect(p) for p in clients))
    drained = sample(process)
    await asyncio.sleep(4)
    post = sample(process)
    await asyncio.sleep(3)
    settled = sample(process)
    latencies.sort()
    return dict(idle=interval(start,idle),login=interval(idle,active),movement=interval(active,end),
                disconnect=interval(end,drained),post_disconnect=interval(post,settled),logins=len(clients),unique_monster_enter=len(seen),
                validated_moves=len(latencies),rounds=rounds,
                rtt_ms={str(p):round(latencies[math.ceil(len(latencies)*p/100)-1],2) for p in (50,95,99,100)})


def run(args):
    with socket.socket() as sock:
        sock.bind(('127.0.0.1',PORT))
    log = BUILD/'mass-server.log'
    started = clock()
    with log.open('wb') as output:
        child = subprocess.Popen([BUILD/'server.exe'],cwd=ROOT/'TP_2023192003/TP_2023192003',
            env=dict(os.environ,GMSEV_MONSTER_COUNT=str(args.monsters)),stdout=output,
            stderr=subprocess.STDOUT,creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            process = psutil.Process(child.pid)
            while b'[READY] Isolated IOCP server' not in log.read_bytes():
                if child.poll() is not None or clock()-started>60:
                    raise RuntimeError('startup failed; see mass-server.log')
                time.sleep(.02)
            ready_ms = round((clock()-started)*1000)
            if f'Monsters={args.monsters} '.encode() not in log.read_bytes():
                raise RuntimeError('unexpected monster count')
            result = asyncio.run(asyncio.wait_for(exercise(process,args.clients,args.rounds),120))
            result.update(route='horizontal +/-4, 2 requests/s target',monsters=args.monsters,ready_ms=ready_ms,logical_cpus=os.cpu_count())
            logs=log.read_bytes()
            samples=[int(v) for v in re.findall(rb'\[MASS\] active=(\d+)',logs)]
            if not samples or samples[-1]!=0 or (args.monsters==200000 and not max(samples)):
                raise RuntimeError(f'check sampled active counts: {samples}')
            result.update(active_samples_1s=samples,completion_errors=logs.count(b'Completion failed'))
            print(json.dumps(result,indent=2))
        finally:
            if child.poll() is None:
                child.kill()
            child.wait()


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--clients',type=int,default=1000)
    parser.add_argument('--rounds',type=int,default=30)
    parser.add_argument('--monsters',type=int,default=200000)
    args=parser.parse_args()
    if not (1<=args.clients<=1000 and 1<=args.rounds<=120 and 0<=args.monsters<=200000):
        parser.error('clients 1..1000, rounds 1..120, monsters 0..200000')
    run(args)
