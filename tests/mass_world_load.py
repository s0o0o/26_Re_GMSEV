"""Loopback-only distributed field benchmark. Build tests/build-mass-world.cmd first."""
import argparse
import ctypes
import mmap
import uuid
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


def breakdown(samples, mapping):
    freq = ctypes.c_longlong()
    ctypes.windll.kernel32.QueryPerformanceFrequency(ctypes.byref(freq))
    rows = []
    for actor, token, start, end in samples:
        ticks = struct.unpack_from('<4q',mapping,32*(actor*120+token-1))
        if not ticks[0] or list(ticks)!=sorted(ticks):
            raise ValueError('missing or invalid timing row')
        dequeue, before, locked, submitted = (v/freq.value for v in ticks)
        if dequeue<start-.001 or submitted>end+.05:
            raise ValueError('clock mismatch')
        rows.append((end-start,dequeue-start,before-dequeue,locked-before,submitted-locked,
                     end-submitted,actor,token))
    rows.sort(reverse=True)
    labels = ['rtt','to_dequeue','dispatch','world_wait','until_submit_return','to_client']
    def summary(data):
        return dict(zip(labels,[round(1000*sum(col)/len(data),3)
                                for col in list(zip(*data))[:6]]))
    return dict(worst_ms=summary(rows[:1]),worst_actor_token=rows[0][-2:],
                slowest_1pct_mean_ms=summary(rows[:math.ceil(.01*len(rows))]),
                above_500ms=sum(r[0]>.5 for r in rows))


async def exercise(process, count, rounds, mapping, combat):
    samples=[]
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
        expected=(10+index%100*20,20+index//100*40) if count>1000 else (25+index%40*50,40+index//40*80)
        if not combat and (x,y)!=expected:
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
            end=clock()
            samples.append((actor,step+1,start,end))
            latencies.append((end-start)*1000)

    start = sample(process)
    await asyncio.sleep(3)
    idle = sample(process)
    batch=250 if count>1000 and combat else 25
    for base in range(0,count,batch):
        await asyncio.gather(*(login(i) for i in range(base,min(count,base+batch))))
    if len({c[2] for c in clients})!=count:
        raise ValueError('duplicate session')
    active = sample(process)
    if combat:
        from mass_combat import battle
        results = await battle(clients)
    else:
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
    if combat:
        return dict(logins=len(clients),login=interval(idle,active),combat=interval(active,end),
                    disconnect=interval(end,drained),post_disconnect=interval(post,settled),**results)
    latencies.sort()
    return dict(timing=breakdown(samples,mapping),idle=interval(start,idle),login=interval(idle,active),movement=interval(active,end),
                disconnect=interval(end,drained),post_disconnect=interval(post,settled),logins=len(clients),unique_monster_enter=len(seen),
                validated_moves=len(latencies),rounds=rounds,
                rtt_ms={str(p):round(latencies[math.ceil(len(latencies)*p/100)-1],2) for p in (50,95,99,100)})


def run(args):
    with socket.socket() as sock:
        sock.bind(('127.0.0.1',PORT))
    log = BUILD/'mass-server.log'
    tag = 'Local' + chr(92) + 'GMSEV-' + uuid.uuid4().hex
    mapping=mmap.mmap(-1,600000*32,tagname=tag)
    started = clock()
    with log.open('wb') as output:
        child = subprocess.Popen([BUILD/'server.exe'],cwd=ROOT/'TP_2023192003/TP_2023192003',
            env=dict(os.environ, GMSEV_PROBE=tag, GMSEV_LARGE_GRID=str(int(args.clients>1000)), GMSEV_LEGACY_WORKERS=str(int(args.legacy_workers)), GMSEV_MASS_COMBAT=str(int(args.combat)),
                     GMSEV_MONSTER_COUNT=str(args.monsters)),stdout=output,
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
            result = asyncio.run(asyncio.wait_for(exercise(process,args.clients,args.rounds,mapping,args.combat),360))
            result.update(route='distributed PvE' if args.combat else 'horizontal +/-4, 2 requests/s target',monsters=args.monsters,ready_ms=ready_ms,logical_cpus=os.cpu_count())
            logs=log.read_bytes()
            samples=[int(v) for v in re.findall(rb'\[MASS\] active=(\d+)',logs)]
            if not samples or samples[-1]!=0 or (args.monsters==200000 and not max(samples)):
                raise RuntimeError(f'check sampled active counts: {samples}')
            result.update(spawn_seed=129,workers=int(logs.split(b"[MASS] workers=")[1].split()[0]),active_samples_1s=samples,completion_errors=logs.count(b'Completion failed'))
            print(json.dumps(result,indent=2))
        finally:
            if child.poll() is None:
                child.kill()
            child.wait()
            mapping.close()


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--clients',type=int,default=1000)
    parser.add_argument('--rounds',type=int,default=30)
    parser.add_argument('--monsters',type=int,default=200000)
    parser.add_argument('--combat',action='store_true')
    parser.add_argument('--legacy-workers',action='store_true')
    args=parser.parse_args()
    if args.combat and args.monsters!=200000:
        parser.error('combat requires the full 200000-monster population')
    if not (1<=args.clients<=5000 and 1<=args.rounds<=120 and 0<=args.monsters<=200000):
        parser.error('clients 1..5000, rounds 1..120, monsters 0..200000')
    run(args)
