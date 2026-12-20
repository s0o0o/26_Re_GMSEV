"""Three synchronized attack waves, one real connection per participant."""
import asyncio
import math
import struct
from time import perf_counter


async def battle(clients):
    large = len(clients)>1000
    misses = []
    hp = {}
    seeds = {p[2]:40 for p in clients}
    xp = {p[2]:[1,0] for p in clients}
    deaths = set()
    winners = set()
    replies, spreads = [], []

    async def verify(peer, started):
        r,_,actor,_,_ = peer
        strikes = {}
        dying = set()
        rewards = []
        while True:
            size,kind = await r.readexactly(2)
            if size<2 or kind==9:
                raise ValueError(f'attack rejected: actor={actor}, type={kind}')
            data = await r.readexactly(size-2)
            if kind == 19:
                if not large or data!=bytes([2]) or strikes or dying or rewards:
                    raise ValueError('unexpected attack feedback')
                misses.append(actor)
                replies.append((perf_counter()-started)*1000)
                return
            if kind == 14:
                target,attacker,left,remaining = struct.unpack('<iihi',data)
                if large and attacker!=actor:
                    continue  # nearby player broadcast
                if attacker!=actor or target in strikes or not 10000<=target<210000:
                    raise ValueError('wrong or duplicate hit')
                expected = max(0,hp.get(target,5)-2)
                seeds[actor]-=1
                if left!=expected or remaining!=seeds[actor] or target in deaths:
                    raise ValueError('HP/seed delta mismatch')
                hp[target]=strikes[target]=left
                if left==0:
                    dying.add(target)
            elif kind == 16:
                target, = struct.unpack('<i',data)
                if large and target not in dying:
                    continue
                dying.remove(target)
                deaths.add(target)
                winners.add(actor)
                level,exp=xp[actor]
                exp += 20 if (target-10000)%3==2 else 10
                if exp>=10*(level+1):
                    exp-=10*(level+1)
                    level+=1
                xp[actor]=[level,exp]
                rewards.append((level,exp,seeds[actor]))
            elif kind == 8:
                who,health,level,exp,remaining,reason=struct.unpack('<ihhiii',data)
                if who!=actor or reason or (level,exp,remaining)!=rewards.pop(0):
                    raise ValueError('reward mismatch')
            elif kind == 17:
                count, = struct.unpack_from('<i',data)
                if not 1<=count<=5 or dying or rewards or len(strikes)!=count:
                    raise ValueError('incomplete attack response')
                entries={target:left for target,left,_ in struct.iter_unpack('<iii',data[8:])}
                if entries!=strikes:
                    raise ValueError('target summary mismatch')
                replies.append((perf_counter()-started)*1000)
                return

    for wave in range(3):
        starts=[]
        for _,w,actor,_,_ in clients:
            packet=struct.pack('<BBiiiiii',26,10,actor,0,0,30,seeds[actor],2)
            starts.append(perf_counter())
            w.write(packet)
        spreads.append(round((starts[-1]-starts[0])*1000,2))
        await asyncio.gather(*(verify(peer,t) for peer,t in zip(clients,starts)))
    if not large and len(winners)!=len(clients):
        raise ValueError(f'only {len(winners)} participants scored a kill')
    replies.sort()
    return dict(waves=3, wave_send_span_ms=spreads, attack_replies=len(replies),
                no_target=len(misses), confirmed_attacks=len(replies)-len(misses),
                hits=sum(40-n for n in seeds.values()), unique_kills=len(deaths),
                players_with_kill=len(winners),
                wave_reply_ms={str(p):round(replies[math.ceil(len(replies)*p/100)-1],2)
                               for p in (50,95,99,100)})
