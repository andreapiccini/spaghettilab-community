import ctypes as C,json,plistlib,subprocess,re
from pathlib import Path
r=Path(__file__).resolve().parent;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'One host-side reset of exact nativeUSB target only, no hub/controller reset, no interface detach, flash/eFuse/key/boot metadata changes','reset_attempted':False};ctx=C.c_void_p();listing=C.POINTER(C.c_void_p)();handle=C.c_void_p();lib=None
try:
 raw=plistlib.loads(subprocess.check_output(['/usr/sbin/ioreg','-p','IOUSB','-a','-l']));found=[]
 def visit(x):
  if isinstance(x,dict):
   if x.get('idVendor')==0x303a and x.get('idProduct')==0x1001:found.append({k:x.get(k) for k in ['USB Serial Number','locationID','USB Address','USB Product Name']})
   for z in x.values():visit(z)
  elif isinstance(x,list):
   for z in x:visit(z)
 visit(raw);assert len(found)==1 and found[0]['USB Serial Number']=='02:00:00:00:00:01','Uncertain cached target identity';d=found[0];v['identity']=d;location=d['locationID'];bus=(location>>24)&255;chain=[]
 for shift in range(20,-1,-4):
  x=(location>>shift)&15
  if x:chain.append(x)
 v['expected_route']={'bus':bus,'address':d['USB Address'],'ports':chain};assert subprocess.run(['lsof','-t','/dev/cu.usbmodem101'],capture_output=True).returncode==1,'USB owner exists'
 class Desc(C.Structure):
  _fields_=[('length',C.c_uint8),('dtype',C.c_uint8),('usb',C.c_uint16),('cls',C.c_uint8),('sub',C.c_uint8),('proto',C.c_uint8),('maxpacket',C.c_uint8),('vid',C.c_uint16),('pid',C.c_uint16),('release',C.c_uint16),('manufacturer',C.c_uint8),('product',C.c_uint8),('serial',C.c_uint8),('configs',C.c_uint8)]
 assert C.sizeof(Desc)==18;lib=C.CDLL('/opt/homebrew/opt/libusb/lib/libusb-1.0.dylib');ptr=C.c_void_p
 for name,args,result in [('init',[C.POINTER(ptr)],C.c_int),('get_device_list',[ptr,C.POINTER(C.POINTER(ptr))],C.c_ssize_t),('get_device_descriptor',[ptr,C.POINTER(Desc)],C.c_int),('get_bus_number',[ptr],C.c_uint8),('get_device_address',[ptr],C.c_uint8),('get_port_numbers',[ptr,C.POINTER(C.c_uint8),C.c_int],C.c_int),('open',[ptr,C.POINTER(ptr)],C.c_int),('reset_device',[ptr],C.c_int),('close',[ptr],None),('free_device_list',[C.POINTER(ptr),C.c_int],None),('exit',[ptr],None),('error_name',[C.c_int],C.c_char_p)]:
  fn=getattr(lib,'libusb_'+name);fn.argtypes=args;fn.restype=result
 assert lib.libusb_init(C.byref(ctx))==0;n=lib.libusb_get_device_list(ctx,C.byref(listing));assert n>=0;matches=[];v['native_candidates']=[]
 for i in range(n):
  desc=Desc()
  if lib.libusb_get_device_descriptor(listing[i],C.byref(desc)) or (desc.vid,desc.pid)!=(0x303a,0x1001):continue
  ports=(C.c_uint8*8)();count=lib.libusb_get_port_numbers(listing[i],ports,8);route={'bus':lib.libusb_get_bus_number(listing[i]),'address':lib.libusb_get_device_address(listing[i]),'ports':list(ports)[:max(0,count)]};v['native_candidates'].append(route)
  if route==v['expected_route']:matches.append(listing[i])
 assert len(matches)==1,'USB route changed or ambiguous';v['open_code']=lib.libusb_open(matches[0],C.byref(handle));assert v['open_code']==0,'Cannot open exact device';v['reset_attempted']=True;code=lib.libusb_reset_device(handle);v['reset_code']=code;v['reset_result']=lib.libusb_error_name(code).decode();v['completed']=code==0
except BaseException as e:v['error']=repr(e)
finally:
 if lib is not None and ctx.value:
  if handle.value:lib.libusb_close(handle)
  if listing:lib.libusb_free_device_list(listing,1)
  lib.libusb_exit(ctx)
 out.write_text(json.dumps(v,indent=2)+'\n');print({k:v.get(k) for k in ['completed','reset_attempted','reset_code','reset_result','error','expected_route','native_candidates']})
