import sys,json,asyncio
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent.parent/'v1-radio-home-2026-12-23/host-deps'))
from bleak import BleakScanner
async def main():
 service='8f6e0001-52d3-4f4a-9e43-535042424c45';target='SBB-00001c2904c21524'
 results=await BleakScanner.discover(timeout=12,return_adv=True,service_uuids=[service])
 matches=[{'address':device.address,'name':ad.local_name,'rssi':ad.rssi,'service':service} for device,ad in results.values() if ad.local_name and ad.local_name.lower()==target.lower()]
 result={'completed':True,'matches':matches};(r/'scan-result.json').write_text(json.dumps(result,indent=2)+'\n');print(result,flush=True)
asyncio.run(main())
