// Run once at build time. A bad shader fails the build instead of a user's launch.
#include "stage.h"
int wmain(){
    int id=115;
    for(const char* code:{::shader,spider::shader,clown::shader,::shader}){
        for(int fragment=0;fragment<2&&id<=121;fragment++){
            ComPtr<ID3DBlob> bytes,error;
            auto hr=D3DCompile(code,strlen(code),"MJ",nullptr,nullptr,fragment?"fragment":id==121?"guestVertex":"vertex",
                fragment?"ps_5_0":"vs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&bytes,&error);
            if(FAILED(hr)){
                if(error)fprintf(stderr,"%s",(char*)error->GetBufferPointer());
                return 1;
            }
            std::string file="temp/packed/"+std::to_string(id++);
            FILE* out=fopen(file.c_str(),"wb");if(!out)return 2;
            if(fwrite(bytes->GetBufferPointer(),1,bytes->GetBufferSize(),out)!=bytes->GetBufferSize())return 3;
            fclose(out);
        }
    }
    return 0;
}
