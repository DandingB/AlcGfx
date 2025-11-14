#include "d3d12.h"
#include "d3dx12.h"

#include <fstream>
#include <iterator>
#include <vector>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxguid.lib")

const int frameBufferCount = 3;

static const DXGI_FORMAT s_D3d12PixelFormatMap[] =
{
    DXGI_FORMAT_R8G8B8A8_UNORM,
    DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
    DXGI_FORMAT_R32G32B32A32_FLOAT,
    DXGI_FORMAT_D32_FLOAT,
};

static const DXGI_FORMAT s_D3d12VertexFormatMap[] =
{
    DXGI_FORMAT_UNKNOWN,
    DXGI_FORMAT_R32_FLOAT,
    DXGI_FORMAT_R32G32_FLOAT,
    DXGI_FORMAT_R32G32B32_FLOAT,
    DXGI_FORMAT_R32G32B32A32_FLOAT,
};

static const uint8_t s_D3d12VertexFormatSize[] =
{
    0,
    1 * sizeof(float),
    2 * sizeof(float),
    3 * sizeof(float),
    4 * sizeof(float),
};

//static const MTLTextureType s_MTLTextureTypeMap[] =
//{
//    MTLTextureType2D,           // TextureType2D
//    MTLTextureType2DArray,      // TextureType2DArray
//    MTLTextureType2DMultisample,// TextureType2DMultisample
//    MTLTextureTypeCube,         // TextureTypeCube
//    MTLTextureType3D,           // TextureType3D
//};



D3d12Shader::D3d12Shader(std::wstring filepath, std::string entry)
{
    //ComPtr<ID3DBlob> error;
    //D3DCompileFromFile(filepath.c_str(), nullptr, nullptr, entry.c_str(), "vs_5_0", D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION, 0, &m_Blob, &error);

    std::ifstream input(filepath, std::ios::binary);

    std::vector<char> bytes((std::istreambuf_iterator<char>(input)), (std::istreambuf_iterator<char>()));
    m_Bytes = bytes;

    input.close();

    m_Pointer.BytecodeLength = m_Bytes.size();
    m_Pointer.pShaderBytecode = m_Bytes.data();
}

D3d12Shader::~D3d12Shader()
{
}

D3d12Texture::D3d12Texture()
{
}

D3d12Texture::D3d12Texture(AlcTextureDesc* desc, ID3D12Device* device)
{
    m_Descriptor = *desc;

    D3D12_RESOURCE_DESC textureDesc = {};
    textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    textureDesc.Alignment = 0;
    textureDesc.Width = m_Descriptor.width;
    textureDesc.Height = m_Descriptor.height;
    textureDesc.DepthOrArraySize = m_Descriptor.depth;
    textureDesc.MipLevels = m_Descriptor.mipmapLevelCount;
    textureDesc.Format = s_D3d12PixelFormatMap[m_Descriptor.pixelFormat];
    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;
    textureDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    textureDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

    if (desc->usage & AlcTextureUsage::ShaderRead)
        textureDesc.Flags |= D3D12_RESOURCE_FLAG_NONE;
    if (desc->usage & AlcTextureUsage::ShaderWrite)
        textureDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    if (desc->usage & AlcTextureUsage::RenderTarget)
        textureDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    if (desc->usage & AlcTextureUsage::DepthStencil)
        textureDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

    device->CreateCommittedResource(
        &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT),
        D3D12_HEAP_FLAG_NONE,
        &textureDesc,
        desc->usage & AlcTextureUsage::DepthStencil ? D3D12_RESOURCE_STATE_DEPTH_WRITE : D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
        nullptr,
        IID_PPV_ARGS(&m_Resource)
    );
    m_State = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = 1;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_SrvDesc));

    if (!(desc->usage & AlcTextureUsage::DepthStencil))
    {
        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Format = textureDesc.Format;
        srvDesc.Texture2D.MipLevels = 1;
        srvDesc.Texture2D.MostDetailedMip = 0;
        device->CreateShaderResourceView(m_Resource.Get(), &srvDesc, m_SrvDesc->GetCPUDescriptorHandleForHeapStart());
    }
    if (desc->usage & AlcTextureUsage::RenderTarget)
    {
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
        heapDesc.NumDescriptors = 1;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_RtvDesc));
        device->CreateRenderTargetView(m_Resource.Get(), nullptr, m_RtvDesc->GetCPUDescriptorHandleForHeapStart());

        m_RtvDescHandle = m_RtvDesc->GetCPUDescriptorHandleForHeapStart();
    }
    if (desc->usage & AlcTextureUsage::DepthStencil)
    {
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
        heapDesc.NumDescriptors = 1;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;

        D3D12_DEPTH_STENCIL_VIEW_DESC depthStencilDesc = {};
        depthStencilDesc.Format = DXGI_FORMAT_D32_FLOAT;
        depthStencilDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
        depthStencilDesc.Flags = D3D12_DSV_FLAG_NONE;

        device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_DsvDesc));
        device->CreateDepthStencilView(m_Resource.Get(), &depthStencilDesc, m_DsvDesc->GetCPUDescriptorHandleForHeapStart());
    }
}

D3d12Texture::~D3d12Texture()
{
    m_SrvDesc->Release();
    m_RtvDesc->Release();
    m_DsvDesc->Release();
    m_Resource->Release();
}

D3d12Buffer::D3d12Buffer(AlcBufferDesc desc, ID3D12Device* device) : m_Desc(desc)
{
    D3D12_HEAP_PROPERTIES properties;

    switch (m_Desc.access)
    {
    case AlcAccess::Private:
        properties = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
        break;
    case AlcAccess::Shared:
        properties = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
        break;
    default:
        properties = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
        break;
    }

    device->CreateCommittedResource(
        &properties,
        D3D12_HEAP_FLAG_NONE,
        &CD3DX12_RESOURCE_DESC::Buffer((m_Desc.size + 255) & ~255),
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&m_Resource)
    );

    m_State = D3D12_RESOURCE_STATE_GENERIC_READ;

    m_GPUPtr = m_Resource->GetGPUVirtualAddress();
    if (m_Desc.access == AlcAccess::Shared)
    {
        m_Resource->Map(0, nullptr, &m_CPUPtr);
    }

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = 1;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_CbvDesc));

    D3D12_CONSTANT_BUFFER_VIEW_DESC cbvDesc = {};
    cbvDesc.BufferLocation = m_GPUPtr;
    cbvDesc.SizeInBytes = (m_Desc.size + 255) & ~255;
    device->CreateConstantBufferView(&cbvDesc, m_CbvDesc->GetCPUDescriptorHandleForHeapStart());
}

D3d12Buffer::~D3d12Buffer()
{
    if (m_Desc.access == AlcAccess::Shared)
    {
        m_Resource->Unmap(0, nullptr);
    }
}

void* D3d12Buffer::Data()
{
    return m_CPUPtr;
}

D3d12PipelineState::D3d12PipelineState(AlcInputLayout inputLayout, AlcBindingLayout bindingLayout, AlcShader* vertexShader, AlcShader* pixelShader, ID3D12Device* device)
{
    D3d12Shader* d3d12VertexShader = static_cast<D3d12Shader*>(vertexShader);
    D3d12Shader* d3d12PixelShader = static_cast<D3d12Shader*>(pixelShader);

    m_BindingLayout = bindingLayout;

    // Input Layout

    std::vector<D3D12_INPUT_ELEMENT_DESC> inputElements;
    for (int i = 0; i < inputLayout.size(); i++)
    {
        AlcElement& element = inputLayout[i];
        D3D12_INPUT_ELEMENT_DESC d3d12Element;
        d3d12Element.SemanticName = element.semanticName.c_str();
        d3d12Element.SemanticIndex = 0;
        d3d12Element.Format = s_D3d12VertexFormatMap[element.format];
        d3d12Element.InputSlot = 0;
        d3d12Element.AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
        d3d12Element.InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
        d3d12Element.InstanceDataStepRate = 0;
        inputElements.push_back(d3d12Element);

        vertexStride += s_D3d12VertexFormatSize[element.format];
    }

    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc = {};
    inputLayoutDesc.NumElements = inputElements.size();
    inputLayoutDesc.pInputElementDescs = inputElements.data();

    // Sampler

    D3D12_STATIC_SAMPLER_DESC sampler = {};
    sampler.Filter = D3D12_FILTER_COMPARISON_MIN_LINEAR_MAG_MIP_POINT;
    //sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.MipLODBias = 0;
    sampler.MaxAnisotropy = 0;
    sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    sampler.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
    sampler.MinLOD = 0.0f;
    sampler.MaxLOD = D3D12_FLOAT32_MAX;
    sampler.ShaderRegister = 0;
    sampler.RegisterSpace = 0;
    sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    // Root Signature

    uint32_t numSrv = 0;
    uint32_t numCbv = 0;
    uint32_t numUav = 0;

    for (int i = 0; i < bindingLayout.size(); i++)
    {
        AlcBindingDesc& desc = bindingLayout[i];
        if (desc.type == AlcResourceType::Texture && desc.access == AlcResourceAccess::Read)
        {
            numSrv++;
        }
        else if (desc.type == AlcResourceType::Buffer && desc.access == AlcResourceAccess::Read)
        {
            numCbv++;
        }
        else if (desc.access == AlcResourceAccess::ReadWrite)
        {
            numUav++;
        }
    }

    D3D12_DESCRIPTOR_RANGE rangeSrv;
    rangeSrv.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    rangeSrv.NumDescriptors = 32;
    rangeSrv.BaseShaderRegister = 0;
    rangeSrv.RegisterSpace = 0;
    rangeSrv.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_DESCRIPTOR_RANGE rangeUav;
    rangeUav.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
    rangeUav.NumDescriptors = 32;
    rangeUav.BaseShaderRegister = 0;
    rangeUav.RegisterSpace = 0;
    rangeUav.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_DESCRIPTOR_RANGE rangeCbv;
    rangeCbv.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
    rangeCbv.NumDescriptors = 32;
    rangeCbv.BaseShaderRegister = 0;
    rangeCbv.RegisterSpace = 0;
    rangeCbv.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_ROOT_PARAMETER rootParameters[3];
    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[0].DescriptorTable.NumDescriptorRanges = 1;
    rootParameters[0].DescriptorTable.pDescriptorRanges = &rangeSrv;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[1].DescriptorTable.NumDescriptorRanges = 1;
    rootParameters[1].DescriptorTable.pDescriptorRanges = &rangeUav;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;
    rootParameters[2].DescriptorTable.pDescriptorRanges = &rangeCbv;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;


    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.NumParameters = (UINT)(sizeof(rootParameters) / sizeof(rootParameters[0]));
    rootSignatureDesc.pParameters = rootParameters;
    rootSignatureDesc.NumStaticSamplers = 1;
    rootSignatureDesc.pStaticSamplers = &sampler;
    rootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;


    ComPtr<ID3DBlob> signature;
    ComPtr<ID3DBlob> error;
    HRESULT hr = D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &signature, &error);

    if (FAILED(hr))
    {
        OutputDebugStringA((char*)error->GetBufferPointer());
        return;
    }

    device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&m_D3d12RootSignature));

    // Pipeline

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.InputLayout = inputLayoutDesc;
    psoDesc.pRootSignature = m_D3d12RootSignature.Get();
    psoDesc.VS = d3d12VertexShader->m_Pointer;
    psoDesc.PS = d3d12PixelShader->m_Pointer;
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    psoDesc.NumRenderTargets = 1;

    device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&m_D3d12PipelineState));
}

D3d12PipelineState::D3d12PipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader, ID3D12Device* device)
{
    D3d12Shader* d3d12ComputeShader = static_cast<D3d12Shader*>(computeShader);

    m_BindingLayout = bindingLayout;

    D3D12_STATIC_SAMPLER_DESC sampler = {};
    sampler.Filter = D3D12_FILTER_COMPARISON_MIN_LINEAR_MAG_MIP_POINT;
    //sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.MipLODBias = 0;
    sampler.MaxAnisotropy = 0;
    sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    sampler.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
    sampler.MinLOD = 0.0f;
    sampler.MaxLOD = D3D12_FLOAT32_MAX;
    sampler.ShaderRegister = 0;
    sampler.RegisterSpace = 0;
    sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    // Root Signature

    for (int i = 0; i < bindingLayout.size(); i++)
    {
        AlcBindingDesc& desc = bindingLayout[i];
        if (desc.type == AlcResourceType::Texture && desc.access == AlcResourceAccess::Read)
        {
            numSrv++;
        }
        else if (desc.type == AlcResourceType::Buffer && desc.access == AlcResourceAccess::Read)
        {
            numCbv++;
        }
        else if (desc.access == AlcResourceAccess::ReadWrite)
        {
            numUav++;
        }
    }

    D3D12_DESCRIPTOR_RANGE rangeSrv;
    rangeSrv.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    rangeSrv.NumDescriptors = 32;
    rangeSrv.BaseShaderRegister = 0;
    rangeSrv.RegisterSpace = 0;
    rangeSrv.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_DESCRIPTOR_RANGE rangeUav;
    rangeUav.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
    rangeUav.NumDescriptors = 32;
    rangeUav.BaseShaderRegister = 0;
    rangeUav.RegisterSpace = 0;
    rangeUav.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_DESCRIPTOR_RANGE rangeCbv;
    rangeCbv.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
    rangeCbv.NumDescriptors = 32;
    rangeCbv.BaseShaderRegister = 0;
    rangeCbv.RegisterSpace = 0;
    rangeCbv.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_ROOT_PARAMETER rootParameters[3];
    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[0].DescriptorTable.NumDescriptorRanges = 1;
    rootParameters[0].DescriptorTable.pDescriptorRanges = &rangeSrv;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[1].DescriptorTable.NumDescriptorRanges = 1;
    rootParameters[1].DescriptorTable.pDescriptorRanges = &rangeUav;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;
    rootParameters[2].DescriptorTable.pDescriptorRanges = &rangeCbv;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;


    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.NumParameters = (UINT)(sizeof(rootParameters) / sizeof(rootParameters[0]));
    rootSignatureDesc.pParameters = rootParameters;
    rootSignatureDesc.NumStaticSamplers = 1;
    rootSignatureDesc.pStaticSamplers = &sampler;
    rootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;


    ComPtr<ID3DBlob> signature;
    ComPtr<ID3DBlob> error;
    HRESULT hr = D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &signature, &error);

    if (FAILED(hr))
    {
        OutputDebugStringA((char*)error->GetBufferPointer());
        return;
    }

    device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&m_D3d12RootSignature));

    // Pipeline

    D3D12_COMPUTE_PIPELINE_STATE_DESC computePsoDesc = {};
    computePsoDesc.pRootSignature = m_D3d12RootSignature.Get();
    computePsoDesc.CS.pShaderBytecode = d3d12ComputeShader->m_Pointer.pShaderBytecode;
    computePsoDesc.CS.BytecodeLength = d3d12ComputeShader->m_Pointer.BytecodeLength;
    computePsoDesc.NodeMask = 0;
    computePsoDesc.CachedPSO.pCachedBlob = NULL;
    computePsoDesc.CachedPSO.CachedBlobSizeInBytes = 0;
    computePsoDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;

    device->CreateComputePipelineState(&computePsoDesc, IID_PPV_ARGS(&m_D3d12PipelineState));
}

D3d12CommandBuffer::D3d12CommandBuffer(ID3D12Device* device) 
    : deviceReference(device)
{
    for (int i = 0; i < 3; i++)
    {
        D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc = {};
        descriptorHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        descriptorHeapDesc.NumDescriptors = 1024;
        descriptorHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

        device->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(&m_GPUVisibleHeap_SrvUavCbv[i]));

        device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_D3d12CommandAllocator[i]));
    }

    device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_D3d12CommandAllocator[currentFrame].Get(), NULL, IID_PPV_ARGS(&m_D3d12CommandList));
    m_D3d12CommandList->Close();

    m_DescriptorHandleIncrementSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
}

void D3d12CommandBuffer::BeginRenderPass(RenderPassOptions& options)
{
    D3D12_CPU_DESCRIPTOR_HANDLE handles[8];

    float clear[4] = { 0,0,0,1 };

    int n = 0;
    for (int i = 0; i < 8; i++)
    {        
        D3d12Texture* texture = static_cast<D3d12Texture*>(options.colorAttachment[i]);
        if (!texture)
            break;


        m_D3d12CommandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(texture->m_Resource.Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET));


        if (options.clear)
            m_D3d12CommandList->ClearRenderTargetView(texture->m_RtvDescHandle, clear, 0, nullptr);

        handles[i] = texture->m_RtvDescHandle;
        n++;
    }

    D3d12Texture* depthtexture = static_cast<D3d12Texture*>(options.depthAttachment);
    if (depthtexture)
    {
        m_D3d12CommandList->ClearDepthStencilView(depthtexture->m_DsvDesc->GetCPUDescriptorHandleForHeapStart(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
    }

    m_D3d12CommandList->OMSetRenderTargets(n, handles, FALSE, depthtexture ? &(depthtexture->m_DsvDesc->GetCPUDescriptorHandleForHeapStart()) : nullptr);

    D3D12_VIEWPORT viewport;
    D3D12_RECT scissorRect;

    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    viewport.Width = 500;
    viewport.Height = 500;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    scissorRect.left = 0;
    scissorRect.top = 0;
    scissorRect.right = 500;
    scissorRect.bottom = 500;

    m_D3d12CommandList->RSSetViewports(1, &viewport);
    m_D3d12CommandList->RSSetScissorRects(1, &scissorRect);
}

void D3d12CommandBuffer::SetRenderPipeline(AlcPipelineState* state)
{
    D3d12PipelineState* d3d12PipelineState = static_cast<D3d12PipelineState*>(state);

    m_D3d12CommandList->SetGraphicsRootSignature(d3d12PipelineState->m_D3d12RootSignature.Get());
    m_D3d12CommandList->SetPipelineState(d3d12PipelineState->m_D3d12PipelineState.Get());

    m_CurrentPipelineState = d3d12PipelineState;
}

void D3d12CommandBuffer::SetComputePipeline(AlcPipelineState* state)
{
    D3d12PipelineState* d3d12PipelineState = static_cast<D3d12PipelineState*>(state);

    m_D3d12CommandList->SetComputeRootSignature(d3d12PipelineState->m_D3d12RootSignature.Get());
    m_D3d12CommandList->SetPipelineState(d3d12PipelineState->m_D3d12PipelineState.Get());

    m_CurrentPipelineState = d3d12PipelineState;
}

void D3d12CommandBuffer::BindDynamicBuffer(int slot, void* buffer, size_t size)
{
    assert(m_CurrentPipelineState);

    // Constant buffers must be 256-byte aligned.
    //auto heapAllococation = m_UploadBuffer->Allocate(sizeInBytes, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
    //memcpy(heapAllococation.CPU, bufferData, sizeInBytes);

    //m_D3d12CommandList->SetGraphicsRootConstantBufferView(rootParameterIndex, heapAllococation.GPU);
}

void D3d12CommandBuffer::BindBuffer(int slot, AlcBuffer* buffer)
{
    assert(m_CurrentPipelineState);

    D3d12Buffer* d3d12Buffer = static_cast<D3d12Buffer*>(buffer);

    AlcBindingDesc& binding = m_CurrentPipelineState->m_BindingLayout.at(slot);
    if (binding.access == AlcResourceAccess::Read)
    {
        m_DescriptorCacheCBV[binding.shaderRegister] = d3d12Buffer->m_CbvDesc->GetCPUDescriptorHandleForHeapStart();
    }
    else if (binding.access == AlcResourceAccess::ReadWrite)
    {
        m_DescriptorCacheUAV[binding.shaderRegister] = d3d12Buffer->m_CbvDesc->GetCPUDescriptorHandleForHeapStart();
    }
}

void D3d12CommandBuffer::BindTexture(int slot, AlcTexture* texture)
{
    assert(m_CurrentPipelineState);

    D3d12Texture* d3d12Texture = static_cast<D3d12Texture*>(texture);

    m_D3d12CommandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(d3d12Texture->m_Resource.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE));

    AlcBindingDesc& binding = m_CurrentPipelineState->m_BindingLayout.at(slot);
    if (binding.access == AlcResourceAccess::Read)
    {
        m_DescriptorCacheSRV[binding.shaderRegister] = d3d12Texture->m_SrvDesc->GetCPUDescriptorHandleForHeapStart();
    }
    else if (binding.access == AlcResourceAccess::ReadWrite)
    {
        m_DescriptorCacheUAV[binding.shaderRegister] = d3d12Texture->m_SrvDesc->GetCPUDescriptorHandleForHeapStart();
    }
}

void D3d12CommandBuffer::BindVertexBuffer(AlcBuffer* buffer)
{
    assert(m_CurrentPipelineState);

    D3d12Buffer* d3d12Buffer = static_cast<D3d12Buffer*>(buffer);

    D3D12_VERTEX_BUFFER_VIEW vertexBufferView;
    vertexBufferView.BufferLocation = d3d12Buffer->m_Resource->GetGPUVirtualAddress();
    vertexBufferView.StrideInBytes = m_CurrentPipelineState->vertexStride;
    vertexBufferView.SizeInBytes = d3d12Buffer->m_Desc.size;

    m_D3d12CommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_D3d12CommandList->IASetVertexBuffers(0, 1, &vertexBufferView);
}

void D3d12CommandBuffer::BindIndexBuffer(AlcBuffer* buffer)
{
    assert(m_CurrentPipelineState);

    D3d12Buffer* d3d12Buffer = static_cast<D3d12Buffer*>(buffer);

    D3D12_INDEX_BUFFER_VIEW indexBufferView;
    indexBufferView.BufferLocation = d3d12Buffer->m_Resource->GetGPUVirtualAddress();
    indexBufferView.Format = DXGI_FORMAT_R32_UINT;
    indexBufferView.SizeInBytes = d3d12Buffer->m_Desc.size;

    m_D3d12CommandList->IASetIndexBuffer(&indexBufferView);
}

void D3d12CommandBuffer::Draw(size_t vertexCount)
{
    CopyStagedDescriptors(false);
    m_D3d12CommandList->DrawInstanced(vertexCount, 1, 0, 0);
}

void D3d12CommandBuffer::DrawIndexed(size_t indexCount)
{
    CopyStagedDescriptors(false);
    m_D3d12CommandList->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);
}

void D3d12CommandBuffer::Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ)
{
    CopyStagedDescriptors(true);
    m_D3d12CommandList->Dispatch(threadGroupCountX, threadGroupCountY, threadGroupCountZ);
}

void D3d12CommandBuffer::Reset(int frameIndex)
{
    m_D3d12CommandAllocator[frameIndex]->Reset();
    m_D3d12CommandList->Reset(m_D3d12CommandAllocator[frameIndex].Get(), nullptr);
    currentFrame = frameIndex;
}

void D3d12CommandBuffer::CopyStagedDescriptors(bool compute)
{
    
    CD3DX12_GPU_DESCRIPTOR_HANDLE m_CurrentGPUDescriptorHandle{ m_GPUVisibleHeap_SrvUavCbv[currentFrame]->GetGPUDescriptorHandleForHeapStart() };
    CD3DX12_CPU_DESCRIPTOR_HANDLE m_CurrentCPUDescriptorHandle{ m_GPUVisibleHeap_SrvUavCbv[currentFrame]->GetCPUDescriptorHandleForHeapStart() };

    m_D3d12CommandList->SetDescriptorHeaps(1, m_GPUVisibleHeap_SrvUavCbv[currentFrame].GetAddressOf());

    if (compute)
        m_D3d12CommandList->SetComputeRootDescriptorTable(0, m_CurrentGPUDescriptorHandle);
    else
        m_D3d12CommandList->SetGraphicsRootDescriptorTable(0, m_CurrentGPUDescriptorHandle);

    {
        D3D12_CPU_DESCRIPTOR_HANDLE pDestDescriptorRangeStarts[] = { m_CurrentCPUDescriptorHandle };
        UINT pDestDescriptorRangeSizes[] = { m_CurrentPipelineState->numSrv };

        deviceReference->CopyDescriptors(1, pDestDescriptorRangeStarts, pDestDescriptorRangeSizes, m_CurrentPipelineState->numSrv, m_DescriptorCacheSRV, nullptr, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        m_CurrentCPUDescriptorHandle.Offset(m_CurrentPipelineState->numSrv, m_DescriptorHandleIncrementSize);
        m_CurrentGPUDescriptorHandle.Offset(m_CurrentPipelineState->numSrv, m_DescriptorHandleIncrementSize);
    }

    {
        D3D12_CPU_DESCRIPTOR_HANDLE pDestDescriptorRangeStarts[] = { m_CurrentCPUDescriptorHandle };
        UINT pDestDescriptorRangeSizes[] = { m_CurrentPipelineState->numUav };

        deviceReference->CopyDescriptors(1, pDestDescriptorRangeStarts, pDestDescriptorRangeSizes, m_CurrentPipelineState->numUav, m_DescriptorCacheUAV, nullptr, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        m_CurrentCPUDescriptorHandle.Offset(m_CurrentPipelineState->numUav, m_DescriptorHandleIncrementSize);
        m_CurrentGPUDescriptorHandle.Offset(m_CurrentPipelineState->numUav, m_DescriptorHandleIncrementSize);
    }
    
    {
        D3D12_CPU_DESCRIPTOR_HANDLE pDestDescriptorRangeStarts[] = { m_CurrentCPUDescriptorHandle };
        UINT pDestDescriptorRangeSizes[] = { m_CurrentPipelineState->numCbv };

        deviceReference->CopyDescriptors(1, pDestDescriptorRangeStarts, pDestDescriptorRangeSizes, m_CurrentPipelineState->numCbv, m_DescriptorCacheCBV, nullptr, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        m_CurrentCPUDescriptorHandle.Offset(m_CurrentPipelineState->numCbv, m_DescriptorHandleIncrementSize);
        m_CurrentGPUDescriptorHandle.Offset(m_CurrentPipelineState->numCbv, m_DescriptorHandleIncrementSize);
    }

}





IDXGIAdapter1* GetAdapter(IDXGIFactory4* dxgiFactory)
{
    HRESULT hr;
    IDXGIAdapter1* adapter; // adapters are the graphics card (this includes the embedded graphics on the motherboard)

    int adapterIndex = 0; // we'll start looking for directx 12  compatible graphics devices starting at index 0

    bool adapterFound = false; // set this to true when a good one was found

    // find first hardware gpu that supports d3d 12
    while (dxgiFactory->EnumAdapters1(adapterIndex, &adapter) != DXGI_ERROR_NOT_FOUND)
    {
        DXGI_ADAPTER_DESC1 desc;
        adapter->GetDesc1(&desc);

        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
        {
            // we dont want a software device
            continue;
        }

        // we want a device that is compatible with direct3d 12 (feature level 11 or higher)
        hr = D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0, _uuidof(ID3D12Device), nullptr);
        if (SUCCEEDED(hr))
        {
            adapterFound = true;
            break;
        }

        adapterIndex++;
    }

    if (!adapterFound)
    {
        return nullptr;
    }

    return adapter;
}


D3d12GraphicsDevice::D3d12GraphicsDevice()
{
}

void D3d12GraphicsDevice::Initialize(void* platformWindow)
{
    HWND hWnd = (HWND)platformWindow;
    // Make a DXGI factory
    IDXGIFactory4* dxgiFactory;
    CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&dxgiFactory));

    ID3D12Debug* pdx12Debug = NULL;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&pdx12Debug))))
        pdx12Debug->EnableDebugLayer();

    {
        IDXGIAdapter1* adapter = GetAdapter(dxgiFactory);
        D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_D3d12Device));
    }

    if (pdx12Debug != NULL)
    {
        ID3D12InfoQueue* pInfoQueue = NULL;
        m_D3d12Device->QueryInterface(IID_PPV_ARGS(&pInfoQueue));
        pInfoQueue->Release();
        pdx12Debug->Release();
    }

    {
        D3D12_COMMAND_QUEUE_DESC cqDesc = {};
        cqDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        cqDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        m_D3d12Device->CreateCommandQueue(&cqDesc, IID_PPV_ARGS(&m_D3d12CommandQueue));
    }


    // Create swap chain
    {
        DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
        swapChainDesc.Width = 500;
        swapChainDesc.Height = 500;
        swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        swapChainDesc.Stereo = FALSE;
        swapChainDesc.SampleDesc = { 1, 0 };
        swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapChainDesc.BufferCount = frameBufferCount;
        swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
        swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
        swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

        ComPtr<IDXGISwapChain1> swapChain1;
        dxgiFactory->CreateSwapChainForHwnd(m_D3d12CommandQueue.Get(), hWnd, &swapChainDesc, nullptr, nullptr, &swapChain1);
        swapChain1.As(&m_D3d12SwapChain);

        dxgiFactory->MakeWindowAssociation(hWnd, DXGI_MWA_NO_ALT_ENTER);

        // Get the current back buffer (can be 0,1,2 but most likely 0)
        frameIndex = m_D3d12SwapChain->GetCurrentBackBufferIndex();

        D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
        rtvHeapDesc.NumDescriptors = frameBufferCount;
        rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        m_D3d12Device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&m_RtvDescriptorHeap));

        CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_RtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart());

        UINT rtvDescriptorSize = m_D3d12Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

        for (int i = 0; i < frameBufferCount; i++)
        {
            m_D3d12SwapChain->GetBuffer(i, IID_PPV_ARGS(&m_RenderTargets[i]));
            m_D3d12Device->CreateRenderTargetView(m_RenderTargets[i].Get(), nullptr, rtvHandle); 
            rtvHandle.Offset(1, rtvDescriptorSize);
        }

        m_D3d12Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_Fence));

        for (int i = 0; i < frameBufferCount; i++)
        {
            fenceValues[i] = 0;
        }

        fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);

    }
}

void D3d12GraphicsDevice::Shutdown()
{
}

void D3d12GraphicsDevice::BeginFrame()
{
    // Wait for previous frame
    frameIndex = m_D3d12SwapChain->GetCurrentBackBufferIndex();

    if (m_Fence->GetCompletedValue() < fenceValues[frameIndex])
    {
        m_Fence->SetEventOnCompletion(fenceValues[frameIndex], fenceEvent);
        WaitForSingleObject(fenceEvent, INFINITE);
    }

    fenceValues[frameIndex] = ++fenceValue;

    UINT rtvDescriptorSize = m_D3d12Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_RtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart(), frameIndex, rtvDescriptorSize);

    
    currentBackbuffer.m_RtvDescHandle = rtvHandle;
    currentBackbuffer.m_Resource = m_RenderTargets[frameIndex];
}

void D3d12GraphicsDevice::SubmitFrame(AlcCommandBuffer** commands, size_t count)
{
    ID3D12CommandList* lists[32];

    for (int i = 0; i < count; i++)
    {
        D3d12CommandBuffer* d3d12CommandBuffer = (D3d12CommandBuffer*)commands[i];

        if (i == count - 1)
            d3d12CommandBuffer->m_D3d12CommandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(m_RenderTargets[frameIndex].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT));
        d3d12CommandBuffer->m_D3d12CommandList->Close();

        lists[i] = d3d12CommandBuffer->m_D3d12CommandList.Get();
    }

    m_D3d12CommandQueue->ExecuteCommandLists(count, lists);
    m_D3d12CommandQueue->Signal(m_Fence.Get(), fenceValues[frameIndex]);
    m_D3d12SwapChain->Present(0, DXGI_PRESENT_ALLOW_TEARING);
    m_UsedCommandLists = 0;
}

void D3d12GraphicsDevice::Resize(float width, float height)
{
}

AlcCommandBuffer* D3d12GraphicsDevice::BeginCommandList()
{
    if (m_UsedCommandLists >= m_CommandLists.size())
    {
        m_CommandLists.emplace_back(std::make_unique<D3d12CommandBuffer>(m_D3d12Device.Get()));
    }

    m_CommandLists[m_UsedCommandLists]->Reset(frameIndex);

    return static_cast<AlcCommandBuffer*>(m_CommandLists[m_UsedCommandLists++].get());
}

AlcCommandBuffer* D3d12GraphicsDevice::CreateCommandBuffer()
{
    return nullptr;
}

AlcPipelineState* D3d12GraphicsDevice::CreateGraphicsPipelineState(AlcInputLayout inputLayout, AlcBindingLayout bindingLayout, AlcShader* vertexShader, AlcShader* pixelShader)
{
    D3d12PipelineState* out = new D3d12PipelineState(inputLayout, bindingLayout, vertexShader, pixelShader, m_D3d12Device.Get());
    return out;
}

AlcPipelineState* D3d12GraphicsDevice::CreateComputePipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader)
{
    D3d12PipelineState* out = new D3d12PipelineState(bindingLayout, computeShader, m_D3d12Device.Get());
    return out;
}

AlcBuffer* D3d12GraphicsDevice::CreateBuffer(AlcBufferDesc desc)
{
    D3d12Buffer* out = new D3d12Buffer(desc, m_D3d12Device.Get());
    return out;
}

AlcTexture* D3d12GraphicsDevice::CreateTexture(AlcTextureDesc* desc)
{
    D3d12Texture* out = new D3d12Texture(desc, m_D3d12Device.Get());
    return out;
}

AlcShader* D3d12GraphicsDevice::CreateShader(std::wstring filepath, std::string entry)
{
    D3d12Shader* out = new D3d12Shader(filepath, entry);
    return out;

}

void D3d12GraphicsDevice::CopyToTexture(AlcTexture* dest, void* bytes)
{
}

AlcTexture* D3d12GraphicsDevice::GetCurrentBackbuffer()
{
    return &currentBackbuffer;
}




AlcGraphicsDevice* MakeGraphicsDevice()
{
    return new D3d12GraphicsDevice;
}


