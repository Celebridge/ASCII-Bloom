// Compressed simulation samples are random-access, including after a wake or host change.
- (BOOL)pool:(id<MTLTexture>)target drawable:(id<CAMetalDrawable>)drawable time:(float)t settings:(Settings)s {
    if(!_poolPipeline || !_poolCells)return NO;
    const unsigned w=unsigned(_inkColumns),h=w==576?202:w==720?252:w==1008?353:302;
    if(!_pool || !_stroke || _cells.width!=w || _strokeHidesButterfly!=_hideInkButterfly){
        _pool=[NSData dataWithContentsOfFile:[_inkRoot stringByAppendingPathComponent:@"Pool.bin"] options:NSDataReadingMappedIfSafe error:nil];
        NSData *ink=[NSData dataWithContentsOfFile:[_inkRoot stringByAppendingPathComponent:[NSString stringWithFormat:@"%u.ink",w]]];
        if(ink.length!=w*h*4 || _pool.length<4*2113)return NO;
        _stroke=[_device newBufferWithBytes:ink.bytes length:ink.length options:MTLResourceStorageModeShared];
        if(!_stroke)return NO;
        _strokeHidesButterfly=_hideInkButterfly;
        if(!_hideInkButterfly) ink::paintButterfly(static_cast<uint16_t *>(_stroke.contents),w,h);
        _surgeWidth=0; // Reconstruct the rinse from the new ink mask.
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];
        d.usage=MTLTextureUsageShaderWrite|MTLTextureUsageShaderRead;
        _cells=[_device newTextureWithDescriptor:d];
        if(!_cells||!_stroke)return NO;
    }
    const int n=std::clamp(int(t*24),0,2111);
    const auto *index=(const uint32_t *)_pool.bytes;
    if(index[n]>=index[n+1]||index[n+1]>_pool.length)return NO;
    constexpr size_t size=360*203*2;
    NSUInteger slot=_draws%3;
    if(!_flow[slot]){
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG8Unorm width:360 height:203 mipmapped:NO];
        d.storageMode=MTLStorageModeShared;
        _flow[slot]=[_device newTextureWithDescriptor:d];
    }
    if(!_flow[slot])return NO;
    _field.resize(size);
    if(compression_decode_buffer(_field.data(),size,(const uint8_t *)_pool.bytes+index[n],index[n+1]-index[n],nullptr,COMPRESSION_ZLIB)!=size)return NO;
    if(!_hideInkButterfly) ink::brushWake(_field.data(),t);
    [_flow[slot] replaceRegion:MTLRegionMake2D(0,0,360,203) mipmapLevel:0 withBytes:_field.data() bytesPerRow:720];
    id<MTLCommandBuffer> cmd=[_queue commandBuffer];
    auto ce=[cmd computeCommandEncoder];
    const float wash=_inkFrame.wash;
    if(wash>0){
        if(!_surge){[ce endEncoding];return NO;}
        const int goal=int(roundf(wash*float(ink::rinseSeconds)*192));
        if(!_surface[0] || goal<_surgeStep || t!=_surgeCut || _surgeOrigin!=_inkFrame.origin || w!=_surgeWidth){
            auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:240 height:135 mipmapped:NO];
            d.usage=MTLTextureUsageShaderWrite|MTLTextureUsageShaderRead;
            d.storageMode=MTLStorageModePrivate;
            for(int k=0;k<2;k++){
                _surface[k]=[_device newTextureWithDescriptor:d];
                _tracers[k]=[_device newTextureWithDescriptor:d];
                if(!_surface[k] || !_tracers[k]){_surface[0]=nil;[ce endEncoding];return NO;}
            }
            _surgeStep=-1;_surgeCut=t;_surgeWidth=w;
            _surgeOrigin=_inkFrame.origin;
        }
        [ce setComputePipelineState:_surge];
        [ce setBuffer:_stroke offset:0 atIndex:0];
        [ce setTexture:_flow[slot] atIndex:4];
        while(_surgeStep<goal){
            int k=(++_surgeStep)&1;
            simd_float4 args={float(_surgeStep),t,_surgeOrigin,float(w)};
            [ce setBytes:&args length:sizeof(args) atIndex:1];
            [ce setTexture:_surface[k^1] atIndex:0];[ce setTexture:_tracers[k^1] atIndex:1];
            [ce setTexture:_surface[k] atIndex:2];[ce setTexture:_tracers[k] atIndex:3];
            [ce dispatchThreadgroups:MTLSizeMake(15,9,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        }
    }else{
        _surgeStep=-1;
        _surface[0]=_surface[1]=nil;
        _tracers[0]=_tracers[1]=nil;
    }
    [ce setTexture:wash>0?_surface[_surgeStep&1]:_flow[slot] atIndex:2];
    [ce setTexture:wash>0?_tracers[_surgeStep&1]:_flow[slot] atIndex:3];
    [ce setTexture:nil atIndex:4];

    [ce setComputePipelineState:_poolCells];
    [ce setTexture:_cells atIndex:0];[ce setTexture:_flow[slot] atIndex:1];
    [ce setBuffer:_stroke offset:0 atIndex:0];const simd_float4 time={t,_inkFrame.wash,_inkFrame.pool,0};
    [ce setBytes:&time length:sizeof(time) atIndex:1];
    [ce dispatchThreadgroups:MTLSizeMake((w+15)/16,(h+15)/16,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
    [ce endEncoding];
    auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture=target;
    pass.colorAttachments[0].loadAction=MTLLoadActionDontCare;
    pass.colorAttachments[0].storeAction=MTLStoreActionStore;
    auto enc=[cmd renderCommandEncoderWithDescriptor:pass];
    if(!enc)return NO;
    s.spare=std::max(0.f,log2f(64.f*h*.615f/target.height)-.25f);
    [enc setRenderPipelineState:_poolPipeline];
    [enc setFragmentTexture:_atlas atIndex:0];[enc setFragmentTexture:_cells atIndex:1];
    [enc setFragmentBytes:&s length:sizeof(s) atIndex:0];
    [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[enc endEncoding];
    if(drawable)[cmd presentDrawable:drawable];
    dispatch_semaphore_t sem=_freeFrames;
    [cmd addCompletedHandler:^(id<MTLCommandBuffer> done){
        if(done.error)NSLog(@"Ink: %@",done.error);
        dispatch_semaphore_signal(sem);
    }];
    [cmd commit];_draws++;
    if(!drawable)[cmd waitUntilCompleted];
    return YES;
}
