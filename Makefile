ifeq ($(OS),Windows_NT)



CXX = g++ -std=gnu++14
LIBS = -ld2d1 -ldwrite
FLAGS = -mwindows -municode --static -g


default: compile

compile:
	$(CXX) main.cpp $(LIBS) $(FLAGS) -o App.exe

compileshaders:
	./tools/dxc/dxc -T vs_6_0 -E VSMain -Fo ./_BUILD/shaders/MeshStaticVS.shaderbin ./Game/shaders/MeshStaticVS.hlsl
	./tools/dxc/dxc -T vs_6_0 -E VSMain -Fo ./_BUILD/shaders/MeshSkinnedVS.shaderbin ./Game/shaders/MeshSkinnedVS.hlsl
	./tools/dxc/dxc -T ps_6_0 -E PSMain -Fo ./_BUILD/shaders/M_Standard_PS.shaderbin ./Game/shaders/M_Standard_PS.hlsl
	./tools/dxc/dxc -T vs_6_0 -E VSMain -Fo ./_BUILD/shaders/FullscreenVS.shaderbin ./Game/shaders/FullscreenVS.hlsl
	./tools/dxc/dxc -T ps_6_0 -E PSMain -Fo ./_BUILD/shaders/DeferredPS.shaderbin ./Game/shaders/DeferredPS.hlsl
	./tools/dxc/dxc -T ps_6_0 -E PSMain -Fo ./_BUILD/shaders/CompositePS.shaderbin ./Game/shaders/CompositePS.hlsl
	./tools/dxc/dxc -T vs_6_0 -E VSMain -Fo ./_BUILD/shaders/CubeVS.shaderbin ./Game/shaders/CubeVS.hlsl
	./tools/dxc/dxc -T ps_6_0 -E PSMain -Fo ./_BUILD/shaders/CubePS.shaderbin ./Game/shaders/CubePS.hlsl
	./tools/dxc/dxc -T ps_6_0 -E PSMain -Fo ./_BUILD/shaders/ColorPS.shaderbin ./Game/shaders/ColorPS.hlsl
	./tools/dxc/dxc -T ps_6_0 -E PSMain -Fo ./_BUILD/shaders/ParallaxPS.shaderbin ./Game/shaders/ParallaxPS.hlsl
	./tools/dxc/dxc -T ps_6_0 -E PSMain -Fo ./_BUILD/shaders/M_Foliage_PS.shaderbin ./Game/shaders/M_Foliage_PS.hlsl
	./tools/dxc/dxc -T cs_6_0 -E CSMain -Fo ./_BUILD/shaders/IrradianceConvolutionCS.shaderbin ./Game/shaders/IrradianceConvolutionCS.hlsl
	./tools/dxc/dxc -T cs_6_0 -E CSMain -Fo ./_BUILD/shaders/PrefilterRoughnessCS.shaderbin ./Game/shaders/PrefilterRoughnessCS.hlsl
	./tools/dxc/dxc -T cs_6_0 -E generateImage -Fo ./_BUILD/shaders/shadercompute.shaderbin ./Game/shaders/shadercompute.hlsl
	./tools/dxc/dxc -T cs_6_0 -E CSMain -Fo ./_BUILD/shaders/GI_TraceCS.shaderbin ./Game/shaders/GI_TraceCS.hlsl
	./tools/dxc/dxc -T cs_6_0 -E CSMain -Fo ./_BUILD/shaders/GI_TemporalCS.shaderbin ./Game/shaders/GI_TemporalCS.hlsl
	./tools/dxc/dxc -T cs_6_0 -E CSMain -Fo ./_BUILD/shaders/GI_DenoiseCS.shaderbin ./Game/shaders/GI_DenoiseCS.hlsl
else


CXX = g++ -std=gnu++14
FRAMEWORKS = -framework Cocoa -framework AppKit -framework Metal -framework MetalKit -framework System -framework QuartzCore -framework Carbon -framework GameController

default: compile

compile:
	$(CXX) $(FRAMEWORKS) ./Game/main.cpp ./Game/Camera.cpp -I./AlcEngine -L"_BUILD" -lAlcEngine -o ./_BUILD/App


compilelib:
	$(CXX) -c AlcEngine/application/Application.cpp -o ./_TEMP/Application.o -IAlcEngine
	$(CXX) -c AlcEngine/animation/Animation.cpp -o ./_TEMP/Animation.o -IAlcEngine
	$(CXX) -c AlcEngine/animation/Skeleton.cpp -o ./_TEMP/Skeleton.o -IAlcEngine
	$(CXX) -c AlcEngine/application/Application.cpp -o ./_TEMP/Application.o -IAlcEngine
	$(CXX) -c AlcEngine/input/InputManager.cpp -o ./_TEMP/InputManager.o -IAlcEngine
	$(CXX) -c AlcEngine/input/InputComponent.cpp -o ./_TEMP/InputComponent.o -IAlcEngine
	$(CXX) -c AlcEngine/platform/Platform_osx.mm -o ./_TEMP/Platform_osx.o -IAlcEngine
	$(CXX) -c AlcEngine/graphics/api/ApiMtl.mm -o ./_TEMP/ApiMtl.o -IAlcEngine
	$(CXX) -c AlcEngine/graphics/Mesh.cpp -o ./_TEMP/Mesh.o -IAlcEngine
	$(CXX) -c AlcEngine/graphics/Material.cpp -o ./_TEMP/Material.o -IAlcEngine
	$(CXX) -c AlcEngine/resources/UUID.cpp -o ./_TEMP/UUID.o -IAlcEngine
	$(CXX) -c AlcEngine/resources/ResourceManager.cpp -o ./_TEMP/ResourceManager.o -IAlcEngine
	$(CXX) -c AlcEngine/system/FileSystem.cpp -o ./_TEMP/FileSystem.o -IAlcEngine
	$(CXX) -c AlcEngine/world/Scene.cpp -o ./_TEMP/Scene.o -IAlcEngine

	$(CXX) -c AlcEngine/imgui/imgui_demo.cpp -o ./_TEMP/imgui_demo.o -IAlcEngine
	$(CXX) -c AlcEngine/imgui/imgui_draw.cpp -o ./_TEMP/imgui_draw.o -IAlcEngine
	$(CXX) -c AlcEngine/imgui/imgui_tables.cpp -o ./_TEMP/imgui_tables.o -IAlcEngine
	$(CXX) -c AlcEngine/imgui/imgui_widgets.cpp -o ./_TEMP/imgui_widgets.o -IAlcEngine
	$(CXX) -c AlcEngine/imgui/imgui.cpp -o ./_TEMP/imgui.o -IAlcEngine
	$(CXX) -c AlcEngine/imgui/backends/imgui_impl_metal.mm -o ./_TEMP/imgui_impl_metal.o -IAlcEngine
	$(CXX) -c AlcEngine/imgui/backends/imgui_impl_osx.mm -o ./_TEMP/imgui_impl_osx.o -IAlcEngine

	ar rcs ./_BUILD/libAlcEngine.a ./_TEMP/Animation.o ./_TEMP/Skeleton.o ./_TEMP/Application.o ./_TEMP/InputManager.o ./_TEMP/InputComponent.o ./_TEMP/Platform_osx.o ./_TEMP/ApiMtl.o ./_TEMP/Mesh.o ./_TEMP/Material.o ./_TEMP/UUID.o ./_TEMP/FileSystem.o ./_TEMP/ResourceManager.o ./_TEMP/Scene.o ./_TEMP/imgui_demo.o ./_TEMP/imgui_draw.o ./_TEMP/imgui_tables.o ./_TEMP/imgui_widgets.o ./_TEMP/imgui.o ./_TEMP/imgui_impl_metal.o ./_TEMP/imgui_impl_osx.o
	

compileshaders:
	$(MAKE)  compileshader SHADER=./Game/shaders/MeshStaticVS.hlsl OUT=MeshStaticVS.shaderbin ENTRY=VSMain PROFILE=vs_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/MeshSkinnedVS.hlsl OUT=MeshSkinnedVS.shaderbin ENTRY=VSMain PROFILE=vs_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/M_Standard_PS.hlsl OUT=M_Standard_PS.shaderbin ENTRY=PSMain PROFILE=ps_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/FullscreenVS.hlsl OUT=FullscreenVS.shaderbin ENTRY=VSMain PROFILE=vs_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/DeferredPS.hlsl OUT=DeferredPS.shaderbin ENTRY=PSMain PROFILE=ps_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/CompositePS.hlsl OUT=CompositePS.shaderbin ENTRY=PSMain PROFILE=ps_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/CubeVS.hlsl OUT=CubeVS.shaderbin ENTRY=VSMain PROFILE=vs_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/CubePS.hlsl OUT=CubePS.shaderbin ENTRY=PSMain PROFILE=ps_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/ColorPS.hlsl OUT=ColorPS.shaderbin ENTRY=PSMain PROFILE=ps_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/ParallaxPS.hlsl OUT=ParallaxPS.shaderbin ENTRY=PSMain PROFILE=ps_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/M_Foliage_PS.hlsl OUT=M_Foliage_PS.shaderbin ENTRY=PSMain PROFILE=ps_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/IrradianceConvolutionCS.hlsl OUT=IrradianceConvolutionCS.shaderbin ENTRY=CSMain PROFILE=cs_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/PrefilterRoughnessCS.hlsl OUT=PrefilterRoughnessCS.shaderbin ENTRY=CSMain PROFILE=cs_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/shadercompute.hlsl OUT=shadercompute.shaderbin ENTRY=generateImage PROFILE=cs_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/GI_TraceCS.hlsl OUT=GI_TraceCS.shaderbin ENTRY=CSMain PROFILE=cs_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/GI_TemporalCS.hlsl OUT=GI_TemporalCS.shaderbin ENTRY=CSMain PROFILE=cs_6_0
	$(MAKE)  compileshader SHADER=./Game/shaders/GI_DenoiseCS.hlsl OUT=GI_DenoiseCS.shaderbin ENTRY=CSMain PROFILE=cs_6_0



# ------------------------------------------------
# Shader compilation section
# ------------------------------------------------

# 	dxc -T vs_6_0 -E VSMain -spirv -Fo ./temp/shaderVS.spv shader.hlsl
# 	spirv-cross ./temp/shaderVS.spv --msl > ./temp/shaderVS.metal --msl-decoration-binding --msl-version 20100
# 	xcrun -sdk macosx metal -o ./temp/shaderVS.ir  -c ./temp/shaderVS.metal
# 	xcrun -sdk macosx metallib -o ./bin/shader.metallib ./temp/shaderVS.ir ./temp/shaderPS.ir

# Configurable shader vars
SHADER   ?= shaderVS        # input HLSL base name (without .hlsl)
ENTRY    ?= VSMain          # HLSL entry point
PROFILE  ?= vs_6_0          # Shader profile, e.g. vs_6_0, ps_6_0

# Output base name (without extension). Defaults to SHADER if not set.
OUT      ?= $(SHADER)

TEMP_DIR := ./_TEMP
BIN_DIR  := ./_BUILD/shaders

HLSL     := $(SHADER)
SPV      := $(TEMP_DIR)/$(OUT).spv
MSL      := $(TEMP_DIR)/$(OUT).metal
IR       := $(TEMP_DIR)/$(OUT).ir
METALLIB := $(BIN_DIR)/$(OUT)

.PHONY: compileshader cleanshaders

# Call this explicitly: `make compileshaders SHADER=... OUT=...`
compileshader: $(METALLIB)

$(SPV): $(HLSL)
	mkdir -p $(TEMP_DIR) $(BIN_DIR)
	dxc -T $(PROFILE) -E $(ENTRY) -spirv -Fo $@ $<

$(MSL): $(SPV)
	spirv-cross $< --msl --msl-decoration-binding --msl-version 20100 > $@

$(IR): $(MSL)
	xcrun -sdk macosx metal -o $@ -c $<

$(METALLIB): $(IR)
	xcrun -sdk macosx metallib -o $@ $<

cleanshaders:
	rm -rf $(TEMP_DIR) $(METALLIB)


endif