ifeq ($(OS),Windows_NT)



CXX = g++ -std=gnu++14
LIBS = -ld2d1 -ldwrite
FLAGS = -mwindows -municode --static -g


default: compile

compile:
	$(CXX) main.cpp $(LIBS) $(FLAGS) -o App.exe



else


CXX = g++ -std=gnu++14
FRAMEWORKS = -framework Cocoa -framework AppKit -framework Metal -framework MetalKit -framework System -framework QuartzCore

default: compile

compile:
	$(CXX) main.cpp Application.cpp bmp.cpp platform/Platform_osx.mm graphics/api/Mtl.mm $(FRAMEWORKS) -o ./bin/App

compileshaders:
	dxc -T vs_6_0 -E VSMain -spirv -Fo ./temp/shaderVS.spv shader.hlsl
	dxc -T ps_6_0 -E PSMain -spirv -Fo ./temp/shaderPS.spv shader.hlsl
	dxc -T cs_6_0 -E generateImage -spirv -Fo ./temp/shadercompute.spv shadercompute.hlsl

	spirv-cross ./temp/shaderVS.spv --msl > ./temp/shaderVS.metal --msl-decoration-binding --msl-version 20100
	spirv-cross ./temp/shaderPS.spv --msl > ./temp/shaderPS.metal --msl-decoration-binding --msl-version 20100
	spirv-cross ./temp/shadercompute.spv --msl > ./temp/shadercompute.metal --msl-decoration-binding --msl-version 20100

	xcrun -sdk macosx metal -o ./temp/shaderVS.ir  -c ./temp/shaderVS.metal
	xcrun -sdk macosx metal -o ./temp/shaderPS.ir  -c ./temp/shaderPS.metal
	xcrun -sdk macosx metal -o ./temp/shadercompute.ir  -c ./temp/shadercompute.metal

	xcrun -sdk macosx metallib -o ./bin/shader.metallib ./temp/shaderVS.ir ./temp/shaderPS.ir
	xcrun -sdk macosx metallib -o ./bin/shadercompute.metallib ./temp/shadercompute.ir

compileshaders2:
	xcrun -sdk macosx metal -o ./temp/shader.ir  -c ./shader.metal
	xcrun -sdk macosx metallib -o ./bin/shader.metallib ./temp/shader.ir

endif