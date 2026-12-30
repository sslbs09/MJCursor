// Members of Renderer. Keep all resources local until every material has decoded.
struct Guest {
    ComPtr<ID3D11Buffer> vertices,indices;
    std::vector<ComPtr<ID3D11ShaderResourceView>> images;
    std::vector<glb::Batch> batches;
    glb::Skeleton skeleton;
    glb::Mode mode=glb::Auto;
    int turn=0;
};
Guest guest;
ComPtr<ID3D11InputLayout> guestLayout;
ComPtr<ID3D11VertexShader> guestShader;
void uploadGuest(const glb::Model& mesh){
    Guest next;next.skeleton=mesh.skeleton;
    if(!guestLayout){
        Asset code(121);
        ok(d->CreateVertexShader(code.data,code.size,nullptr,&guestShader));
        D3D11_INPUT_ELEMENT_DESC e[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,40,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",1,DXGI_FORMAT_R32G32_FLOAT,0,48,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",0,DXGI_FORMAT_R8G8B8A8_UINT,0,56,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,60,D3D11_INPUT_PER_VERTEX_DATA,0}};
        ok(d->CreateInputLayout(e,7,code.data,code.size,&guestLayout));
    }
    D3D11_BUFFER_DESC desc{};desc.Usage=D3D11_USAGE_IMMUTABLE;
    desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;desc.ByteWidth=UINT(mesh.vertices.size()*sizeof(glb::Vertex));
    D3D11_SUBRESOURCE_DATA data{mesh.vertices.data(),0,0};
    ok(d->CreateBuffer(&desc,&data,&next.vertices));
    desc.BindFlags=D3D11_BIND_INDEX_BUFFER;desc.ByteWidth=UINT(mesh.indices.size()*4);
    data.pSysMem=mesh.indices.data();ok(d->CreateBuffer(&desc,&data,&next.indices));
    ComPtr<IWICImagingFactory> factory;
    ok(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(factory.GetAddressOf())));
    size_t texels=0;
    for(auto& bytes:mesh.images){
        ComPtr<IWICStream> stream;ok(factory->CreateStream(&stream));
        ok(stream->InitializeFromMemory(const_cast<BYTE*>(bytes.data()),DWORD(bytes.size())));
        ComPtr<IWICBitmapDecoder> decoder;
        ok(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder));
        ComPtr<IWICBitmapFrameDecode> frame;ok(decoder->GetFrame(0,&frame));
        UINT w=0,h=0;ok(frame->GetSize(&w,&h));
        if(!w||!h||w>4096||h>4096||(texels+=size_t(w)*h)>32*1024*1024)throw glb::Texture;
        ComPtr<IWICFormatConverter> cv;ok(factory->CreateFormatConverter(&cv));
        ok(cv->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        std::vector<Pixel> rgba(w*h);
        ok(cv->CopyPixels(nullptr,4*w,4*w*h,(BYTE*)rgba.data()));
        D3D11_TEXTURE2D_DESC spec{};spec.Width=w;spec.Height=h;spec.ArraySize=spec.SampleDesc.Count=1;
        spec.Format=DXGI_FORMAT_R8G8B8A8_UNORM;spec.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
        spec.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ComPtr<ID3D11Texture2D> tex;ok(d->CreateTexture2D(&spec,nullptr,&tex));
        ctx->UpdateSubresource(tex.Get(),0,nullptr,rgba.data(),w*4,0);
        ComPtr<ID3D11ShaderResourceView> view;ok(d->CreateShaderResourceView(tex.Get(),nullptr,&view));
        ctx->GenerateMips(view.Get());next.images.push_back(view);
    }
    next.batches=mesh.batches;
    guest=std::move(next);
}
void guestPose(Pose p){
    rig=Rig{};
    if(p.bound){
        rig.custom=guest.skeleton.rest.data();
        rig.suit(p);
        rig.centre=2.54f;rig.half=guest.skeleton.span;
        return;
    }
    rig.half=1;rig.centre=0;
    const float t=p.time,a=p.age;
    float nod=.026f*sinf(2.08f*t)+.24f*p.vertical+.24f*p.wheel;
    float roll=p.stride*.085f*sinf(p.phase),spin=0;
    float bounce=.019f*sinf(2.08f*t)+p.stride*.063f*fabsf(sinf(p.phase));
    float squeeze=0;
    if(p.act==Spin)spin=tau*ramp(a/duration[Spin]);
    if(p.act==Hop){
        float u=sat((a-.18f)/.71f);
        bounce+=.157f*4*u*(1-u);
        squeeze=.13f*(bell(a,0,.12f,.15f,.25f)+bell(a,.85f,.96f,1,1.24f));
        roll+=.14f*sinf(tau*u);
    }
    if(p.act==Bow)nod+=.61f*bell(a,0,.45f,.89f,1.57f);
    if(p.act==Groove)roll+=.29f*bell(a,0,.32f,2.86f,3.23f)*sinf(a*9.7f);
    M m=Y(roll)*X(nod)*Z(spin+p.yaw*.82f)*scale(1+.37f*squeeze,1,1-squeeze);
    m.o.z=std::min(.165f,bounce)-.55f*squeeze;rig.bones[0]=m;
}
void drawGuest(){
    ctx->IASetInputLayout(guestLayout.Get());ctx->VSSetShader(guestShader.Get(),nullptr,0);
    UINT stride=sizeof(glb::Vertex),offset=0;
    ctx->IASetVertexBuffers(0,1,guest.vertices.GetAddressOf(),&stride,&offset);
    ctx->IASetIndexBuffer(guest.indices.Get(),DXGI_FORMAT_R32_UINT,0);
    for(const auto& part:guest.batches){
        ID3D11ShaderResourceView* texture=part.image<0?nullptr:guest.images[part.image].Get();
        ctx->PSSetShaderResources(0,1,&texture);
        ctx->DrawIndexed(part.count,part.start,0);
    }
    ctx->IASetInputLayout(layout.Get());ctx->VSSetShader(vs.Get(),nullptr,0);
}
