"""Link the release's packed runtime resources without executing it or exporting models."""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
import hashlib
import sys

RELEASE = '6f1fde76c1d44c700c78eb4a794fca6a0a03089bc4a3ba8b077d982925b2ba0c'
api = c.WinDLL('kernel32',use_last_error=True)
def call(name,result,*args):
    fn=getattr(api,name)
    fn.restype=result
    fn.argtypes=args
    def checked(*items):
        value=fn(*items)
        if not value:raise c.WinError(c.get_last_error())
        return value
    return checked
ptr=c.c_void_p
load=call('LoadLibraryExW',ptr,w.LPCWSTR,ptr,w.DWORD)
free=call('FreeLibrary',w.BOOL,ptr)
find=call('FindResourceW',ptr,ptr,ptr,ptr)
size=call('SizeofResource',w.DWORD,ptr,ptr)
lock=call('LockResource',ptr,ptr)
get=call('LoadResource',ptr,ptr,ptr)
begin=call('BeginUpdateResourceW',ptr,w.LPCWSTR,w.BOOL)
write=call('UpdateResourceW',w.BOOL,ptr,ptr,ptr,w.WORD,ptr,w.DWORD)
end=call('EndUpdateResourceW',w.BOOL,ptr,w.BOOL)
def link(source,output):
    if source.resolve()==output.resolve():raise ValueError('Use a separate output file')
    if hashlib.sha256(source.read_bytes()).hexdigest()!=RELEASE:
        raise ValueError('Select the original MJCursor.exe from release v10.0.0')
    module=load(str(source.resolve()),None,0x02) # LOAD_LIBRARY_AS_DATAFILE
    try:
        handle=begin(str(output.resolve()),False)
        discard=True
        try:
            def transfer(kind,n):
                res=find(module,n,kind)
                amount=size(module,res)
                data=lock(get(module,res))
                write(handle,kind,n,0,data,amount)
                return data,amount
            for i in range(100,115):transfer(10,i)
            for i in range(115,122):
                blob=Path('temp','packed',str(i)).read_bytes()
                write(handle,10,i,0,c.c_char_p(blob),len(blob))
            group,length=transfer(14,1)
            raw=c.string_at(group,length)
            count=int.from_bytes(raw[4:6],'little')
            if count>64 or length<6+count*14:raise ValueError('Invalid icon group')
            for index in range(count):
                start=18+14*index
                transfer(3,int.from_bytes(raw[start:start+2],'little'))
            discard=False
        finally:end(handle,discard)
    finally:free(module)
if __name__=='__main__':link(Path(sys.argv[1]),Path(sys.argv[2]))
