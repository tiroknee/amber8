"""Offline planning only. MeshCore 0ec9083 companion command 62, RadioLib 7.8.1 SX126x."""
import argparse
from math import ceil

def airtime(n, sf, bw, cr):
    symbol_ms = 2**sf / bw
    low_rate = symbol_ms >= 16
    preamble = 32 if sf <= 8 else 16
    groups = max(0, ceil((8*n + 44 - 4*sf)/(4*(sf-2*low_rate))))
    return (preamble + 4.25 + 8 + groups*cr) * symbol_ms

def budget(payload, a):
    # 176-byte companion frame, 5 fixed command bytes, supplied direct path.
    cap = min(a.limit, 165-a.header, 171-a.header-a.relays*a.path_bytes)
    if cap <= 0:
        raise ValueError('No payload space')
    frames = []
    for i in range(0,payload,cap):
        data = min(payload-i,cap) + a.header
        # Header and path length, channel hash, MAC and padded group envelope.
        frames.append(5 + 16*ceil((3+data)/16))
    def tx(path):
        return sum(airtime(n+path*a.path_bytes,a.sf,a.bw,a.cr) for n in frames)
    return [payload,len(frames),sum(frames)+len(frames)*a.relays*a.path_bytes,
            round(tx(a.relays),2),round(sum(tx(h) for h in range(a.relays+1)),2)]

if __name__ == '__main__':
    p=argparse.ArgumentParser(description='Unscoped binary group data, direct path. Explicit LoRa header, CRC on. No retries or delays.')
    p.add_argument('--sf',type=int,choices=range(7,13),default=8)
    p.add_argument('--bw',type=float,default=62.5,help='kHz')
    p.add_argument('--cr',type=int,choices=range(5,9),default=5,help='denominator of 4/x')
    p.add_argument('--relays',type=int,default=0)
    p.add_argument('--path-bytes',type=int,choices=(1,2,3),default=1)
    p.add_argument('--header',type=int,default=12,help='proposed app bytes per fragment')
    p.add_argument('--limit',type=int,default=144,help='desired image bytes per fragment')
    a=p.parse_args()
    if not (0<=a.relays<=63 and a.relays*a.path_bytes<=64 and a.bw>0 and 0<=a.header<165 and a.limit>0):
        p.error('Invalid path, bandwidth, header or fragment size')
    print('kind,image_bytes,packets,source_radio_bytes,source_ms,route_total_ms')
    print('one_byte_id',*budget(1,a),sep=',')
    print('catalog_id',*budget(2,a),sep=',')
    for side in (12,16,20,24,32,48,64):
        for bits,mask in [(1,0),(1,1),(2,0),(2,1),(3,0),(3,1)]:
            size=ceil(side*side*bits/8)+mask*ceil(side*side/8)
            print(f'{side}x{side}_{bits}b'+('_mask' if mask else ''),*budget(size,a),sep=',')
