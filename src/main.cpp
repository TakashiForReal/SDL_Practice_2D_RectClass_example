#include <SDL3/SDL.h>
#include <vector>
#include <iostream>
#include <string>
#include <format>
#include <fstream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <span>
#include <cstring>
#include <filesystem>
#include <array>

int HEIGHT = 600;
int WIDTH = 1000;
int shapes = 0;
auto lastTime{SDL_GetTicks()};
class SDLException final : public std::runtime_error {
public:
    explicit SDLException(const std::string &message) : std::runtime_error(message + "\n" + SDL_GetError()){

    }
};

static std::filesystem::path BasePath;

SDL_GPUShader* LoadShader(
	SDL_GPUDevice* device,
	const std::string &shaderFilename,
	const Uint32 samplerCount,
	const Uint32 uniformBufferCount,
	const Uint32 storageBufferCount,
	const Uint32 storageTextureCount
) {
	// Auto-detect the shader stage from the file name for convenience
	SDL_GPUShaderStage stage;
	if (shaderFilename.contains(".vert"))
	{
		stage = SDL_GPU_SHADERSTAGE_VERTEX;
	}
	else if (shaderFilename.contains(".frag"))
	{
		stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
	}
	else
	{
		SDL_Log("Invalid shader stage!");
		return nullptr;
	}

	std::filesystem::path fullPath;
	const SDL_GPUShaderFormat backendFormats = SDL_GetGPUShaderFormats(device);
	SDL_GPUShaderFormat format{};
	std::string entrypoint = "main";

	if (backendFormats & SDL_GPU_SHADERFORMAT_SPIRV) {
		fullPath = BasePath / "Content/Shaders/Compiled/SPIRV" / (shaderFilename + ".spv");
		format = SDL_GPU_SHADERFORMAT_SPIRV;
	} else if (backendFormats & SDL_GPU_SHADERFORMAT_MSL) {
		fullPath = BasePath / "Content/Shaders/Compiled/MSL" / (shaderFilename + ".msl");
		format = SDL_GPU_SHADERFORMAT_MSL;
		entrypoint = "main0";
	} else if (backendFormats & SDL_GPU_SHADERFORMAT_DXIL) {
		fullPath = BasePath / "Content/Shaders/Compiled/DXIL" / (shaderFilename + ".dxil");
		format = SDL_GPU_SHADERFORMAT_DXIL;
	} else {
		throw SDLException("No supported shader formats availavle");
	}

	std::ifstream file{fullPath,std::ios::binary};
	if(!file){throw std::runtime_error("Couldn't open shader file");}
	std::vector<Uint8> code{std::istreambuf_iterator{file},{}};

	SDL_GPUShaderCreateInfo shaderInfo{
		.code_size = code.size(),
		.code = code.data(),
		.entrypoint = entrypoint.c_str(),
		.format = format,
    	.stage = stage,
		.num_samplers = samplerCount,
		.num_storage_textures = storageTextureCount,
		.num_storage_buffers = storageBufferCount,
		.num_uniform_buffers = uniformBufferCount,
	};

	return SDL_CreateGPUShader(device, &shaderInfo);;
}

struct Vertex {
	glm::vec2 position;
	glm::vec4 colors;
};

std::vector<Vertex> vertices{};

std::vector<Uint32> indices{};

class Rect{
public:
    glm::vec2 position;
    glm::vec2 velocity = {0.0f,0.0f};
	glm::vec2 size;
	const int indexOffset = shapes*4;

    Rect(glm::vec2 startPos,glm::vec2 size) : size(size), position(startPos){
			shapes++;
			vertices.push_back(Vertex{{position.x - size.x / 2, position.y + size.y / 2}, {1.0f, 0.0f, 0.0f, 1.0f}});
			vertices.push_back(Vertex{{position.x + size.x / 2, position.y + size.y / 2}, {0.0f, 1.0f, 0.0f, 1.0f}});
			vertices.push_back(Vertex{{position.x - size.x / 2, position.y - size.y / 2}, {0.0f, 0.0f, 1.0f, 1.0f}});
			vertices.push_back(Vertex{{position.x + size.x / 2, position.y - size.y / 2}, {1.0f, 1.0f, 0.0f, 1.0f}});
			int lastIndex = vertices.size();
			indices.push_back(lastIndex - 4);
			indices.push_back(lastIndex - 3);
			indices.push_back(lastIndex - 1);
			indices.push_back(lastIndex - 4);
			indices.push_back(lastIndex - 2);
			indices.push_back(lastIndex - 1);

		};

    void update(float deltaTime) {
        position += velocity * deltaTime;
		vertices[indexOffset].position = {position.x - size.x / 2, position.y + size.y / 2};
		vertices[indexOffset + 1].position = {position.x + size.x / 2, position.y + size.y / 2};
		vertices[indexOffset + 2].position = {position.x - size.x / 2, position.y - size.y / 2};
		vertices[indexOffset + 3].position = {position.x + size.x / 2, position.y - size.y / 2};
    }
};


Rect rect1({-0.5f,0.0f},{0.12f,0.08f});
Rect rect2({0.5f,0.0f},{0.1f,0.2f});

std::vector<Rect*> rects{
	&rect1,
	&rect2,
};

int main(){
	try{

		// for(auto &v : vertices){
		// 	std::cout << std::format("{}: {},{}", &v - &vertices[0], v.position.x, v.position.y) << std::endl;
		// }
		// for(auto &v : indices){
		// 	std::cout << std::format("{}: {}", &v - &indices[0], v) << std::endl;
		// }
		


	BasePath = SDL_GetBasePath();

    if(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)){throw SDLException("SDL initialization failed");}
    auto *window{SDL_CreateWindow("Test Window",WIDTH,HEIGHT,SDL_WINDOW_HIDDEN)};
    if(!window){throw SDLException("SDL_CreateWindow failed");}

    int windowWidth,windowHeight;
	SDL_GetWindowSize(window,&windowWidth,&windowHeight);

    auto *device{SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, true,nullptr)};
    if(!SDL_ClaimWindowForGPUDevice(device,window)){throw SDLException("Couldn't claim gpu device");}
    std::cout << ("{}",SDL_GetGPUDeviceDriver(device)) << std::endl;

	auto *vertexShader{LoadShader(device,"PositionColor.vert",0,0,0,0)};
    if(!vertexShader){throw SDLException("Couldn't load vertex shader");}

    auto *fragmentShader{LoadShader(device,"SolidColor.frag",0,0,0,0)};
    if(!fragmentShader){throw SDLException("Couldn't load fragment shader");}

	std::array colorTargetDescriptions{
		SDL_GPUColorTargetDescription{
			.format = SDL_GetGPUSwapchainTextureFormat(device,window)
		}
	};

	std::array<SDL_GPUVertexAttribute,2> vertexAttributes{
		{
			{0,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,static_cast<Uint32>(offsetof(Vertex,position))},
			{1,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,static_cast<Uint32>(offsetof(Vertex,colors))}
		}
	};

	std::array<SDL_GPUVertexBufferDescription,1> vertexBufferDescriptions{
		{
			{0,static_cast<Uint32>(sizeof(Vertex)),SDL_GPU_VERTEXINPUTRATE_VERTEX,0}
		}
	};

	SDL_GPUGraphicsPipelineCreateInfo piplineCreateInfo{
		.vertex_shader = vertexShader,
		.fragment_shader = fragmentShader,
		.vertex_input_state = {
			.vertex_buffer_descriptions = vertexBufferDescriptions.data(),
			.num_vertex_buffers = static_cast<Uint32>(vertexBufferDescriptions.size()),
			.vertex_attributes = vertexAttributes.data(),
			.num_vertex_attributes = static_cast<Uint32>(vertexAttributes.size()),
		},
		.target_info = {
			.color_target_descriptions = colorTargetDescriptions.data(),
			.num_color_targets = colorTargetDescriptions.size(),
			.has_depth_stencil_target = false,
		},
		
	};
	auto *pipline{SDL_CreateGPUGraphicsPipeline(device,&piplineCreateInfo)};
	if(!pipline){throw SDLException("Couldn't creat gpu graphics pipline");}

	SDL_ReleaseGPUShader(device,vertexShader);
	SDL_ReleaseGPUShader(device,fragmentShader);


	

	SDL_GPUBufferCreateInfo vertexBufferCreateInfo{
		.usage = SDL_GPU_BUFFERUSAGE_VERTEX,
		.size = static_cast<Uint32>(vertices.size() * sizeof(Vertex))
	};
	auto *vertexBuffer{SDL_CreateGPUBuffer(device,&vertexBufferCreateInfo)};
	if(!vertexBuffer){throw SDLException("Couldn't create gpu buffer");}
	SDL_SetGPUBufferName(device,vertexBuffer,"Vertex Buffer");

	SDL_GPUBufferCreateInfo indexBufferCreateInfo{
		.usage = SDL_GPU_BUFFERUSAGE_INDEX,
		.size = static_cast<Uint32>(indices.size() * sizeof(Uint32))
	};
	auto *indexBuffer{SDL_CreateGPUBuffer(device,&indexBufferCreateInfo)};
	if(!indexBuffer){throw SDLException("Couldn't create gpu buffer");}
	SDL_SetGPUBufferName(device,indexBuffer,"Index Buffer");

	SDL_GPUTransferBufferCreateInfo transferBufferCreateInfo{
		.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
		.size = vertexBufferCreateInfo.size + indexBufferCreateInfo.size
	};
	auto transferBuffer{SDL_CreateGPUTransferBuffer(device,&transferBufferCreateInfo)};
	if(!transferBuffer){throw SDLException("Couldn't create transfer buffer");}

    SDL_ShowWindow(window);
    auto isRunning{true};
    SDL_Event event;

	float windowAspectRatio{static_cast<float>(windowWidth) / static_cast<float>(windowHeight)};
	const auto renderStartTime{SDL_GetTicks()};
    while(isRunning){
		auto transferBufferDataPtr{static_cast<Uint8 *>(SDL_MapGPUTransferBuffer(device,transferBuffer,false))};
		if(!transferBufferDataPtr){throw SDLException("Couldn't map transfer buffer");}
        const auto currentTime{SDL_GetTicks() - renderStartTime};
        const float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;

		for(auto &rect : rects){
			rect->update(deltaTime);
		}


		
		std::span vertexBufferData{reinterpret_cast<Vertex *>(transferBufferDataPtr),vertices.size()};
		std::ranges::copy(vertices,vertexBufferData.begin());
		std::span indexBufferData{reinterpret_cast<Uint32 *>(transferBufferDataPtr + vertexBufferCreateInfo.size),indices.size()};
		std::ranges::copy(indices,indexBufferData.begin());
		
		auto transferCommandBuffer{SDL_AcquireGPUCommandBuffer(device)};
		if(!transferCommandBuffer){throw SDLException("Couldn't acquire gpu command buffer");}
		auto copyPass{SDL_BeginGPUCopyPass(transferCommandBuffer)};
		SDL_GPUTransferBufferLocation source{
			.transfer_buffer = transferBuffer,
		};
		SDL_GPUBufferRegion destination{
			.buffer = vertexBuffer,
			.size = vertexBufferCreateInfo.size
		};
		SDL_UploadToGPUBuffer(copyPass,&source,&destination,false);
	
		source.offset = vertexBufferCreateInfo.size;
		destination.buffer = indexBuffer;
		destination.size = indexBufferCreateInfo.size;
		SDL_UploadToGPUBuffer(copyPass,&source,&destination,false);
	
		
		SDL_EndGPUCopyPass(copyPass);
		if(!SDL_SubmitGPUCommandBuffer(transferCommandBuffer)){throw SDLException("Couldn't submit command buffer");}
		SDL_UnmapGPUTransferBuffer(device, transferBuffer);
		

        while(SDL_PollEvent(&event)){
            switch (event.type){
                case SDL_EVENT_QUIT:
                    isRunning = false;
				case SDL_EVENT_KEY_DOWN:
					if(event.key.key == SDLK_UP || event.key.key == SDLK_W){
						rect1.velocity.y = 1.5f;
					}else if(event.key.key == SDLK_DOWN || event.key.key == SDLK_S){
						rect1.velocity.y = -1.5f;
					}
					break;
				case SDL_EVENT_KEY_UP:
					if(event.key.key == SDLK_UP || event.key.key == SDLK_DOWN ||
						event.key.key == SDLK_W || event.key.key == SDLK_S){
						rect1.velocity.y = 0.0f;
					}
					break;
				break;
                default: break;
            }
        }
        auto commandBuffer{SDL_AcquireGPUCommandBuffer(device)};
        if(!commandBuffer){throw SDLException("Couldn't aquire command buffer");}
        SDL_GPUTexture *swappinchainTexture;

        if(!SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer,window,&swappinchainTexture,nullptr,nullptr))
		{throw SDLException("Couldn't acquire swapchain texture");}

        
        if(swappinchainTexture){
            std::array colorTargets{
				SDL_GPUColorTargetInfo{
					.texture = swappinchainTexture,
					.clear_color = SDL_FColor{0.1f,0.1f,0.1f,1.0f},
					.load_op = SDL_GPU_LOADOP_CLEAR
				}
			};

            auto renderPass{SDL_BeginGPURenderPass(commandBuffer,colorTargets.data(),colorTargets.size(),nullptr)};
			SDL_BindGPUGraphicsPipeline(renderPass,pipline);

			std::array<SDL_GPUBufferBinding,1> bindings{{vertexBuffer,0}};
			SDL_BindGPUVertexBuffers(renderPass,0,bindings.data(),bindings.size());
			SDL_GPUBufferBinding indexBufferBinding{indexBuffer,0};
			SDL_BindGPUIndexBuffer(renderPass,&indexBufferBinding,SDL_GPU_INDEXELEMENTSIZE_32BIT);
			

			SDL_DrawGPUIndexedPrimitives(renderPass,indices.size(),1,0,0,0);
            SDL_EndGPURenderPass(renderPass);
        }
        if(!SDL_SubmitGPUCommandBuffer(commandBuffer)){throw SDLException("Couldn't submit command buffer");}
        
    }
	
	SDL_ReleaseGPUTransferBuffer(device,transferBuffer);
    SDL_Quit();
    return 0;
	}
    catch (const std::exception &e) {
        std::cerr << "Caught exception: " << e.what() << std::endl;
    }
}