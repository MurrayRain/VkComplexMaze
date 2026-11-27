#ifndef VULKAN_WINDOW_HPP
#define VULKAN_WINDOW_HPP
#include "queue.hpp"
#include "framework.hpp"
#include "VkBootstrap.h"

#include <spdlog/spdlog.h>
#define DEPTH_FORMAT vk::Format::eD32SfloatS8Uint
namespace vulkan{
    struct Synchronize{
        vk::Fence fences;
        vk::Semaphore imageAcquired;
        vk::Semaphore renderComplete;
        void Create(vk::Device device);
        void Destroy(vk::Device device);
    };
    class Renderer{
        Image depthStencil;
        Image multiSampled;
        vkb::Swapchain mSwapchain;
        uint32_t currentFrame = 0;
        vk::RenderPass renderPass = VK_NULL_HANDLE;
        std::vector<vk::Framebuffer>framebuffers;
        std::vector<vulkan::Image>swapchainImages;//需要传给记录命令函数
        vk::SampleCountFlagBits sampleCount = vk::SampleCountFlagBits::e1;

        std::vector<vk::CommandPool>commandPool;
        std::vector<vk::CommandBuffer>secondaryCommandBuffers;

        uint32_t threadCount = 0;
        void(*RenderingThreadFun)(vk::CommandBuffer, vk::Format, vk::Format, uint32_t);
        void(*RenderThreadFun)(vk::CommandBuffer, vk::Framebuffer, vk::RenderPass, uint32_t);

        std::vector<Synchronize>synchronize;
        std::vector<vk::CommandBuffer>commandBuffers;

        Renderer() = default;
        ~Renderer() = default;

        // void DestroySwapchain();

        void CreateRenderPass(vk::Device device);
        void CreateRenderPassForMsaa(vk::Device device);
    
        void CreateFrameBuffer(vk::Device device);
        void CreateFrameBufferForMsaa(vk::Device device);
        void CreateDepthImage(vk::Device device, vma::Allocator allocator);
        void CreateMultiSampledImage(vk::Device device, vma::Allocator allocator);
        // void CreateSwapchain(uint32_t width, uint32_t height);

        void CreateSynchronize(vk::Device device);

        void DestroyFrameBuffer(vk::Device device);
        void DestroySynchronize(vk::Device device);
    public:
        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;

        void Cleanup(vk::Device device, vma::Allocator allocator);

        //应该在vulkanwindow类重建交换链;继续提供创建交换链函数指针是因为目前还没有想好怎么把glfwwindow*或相关变量传给RecreateSwapchain函数
        void Render(vk::Device device, const Queue&vulkanQueue, void(*recordCommand)(vk::CommandBuffer, vk::Framebuffer, vk::RenderPass), void(*recreateSwapchain)(void* userData) = nullptr, void* userData = nullptr);
        void Rendering(vk::Device device, const Queue&vulkanQueue, void(*recordCommand)(vk::CommandBuffer, vulkan::Image&, vulkan::Image&, vulkan::Image&), void(*recreateSwapchain)(void* userData) = nullptr, void* userData = nullptr);

        bool RecreateSwapchain(const vkb::Device&device, vma::Allocator allocator, const vk::Extent2D&windowSzie);

        void Setup(const vkb::Device&device, vma::Allocator allocator, const vk::Extent2D&windowSzie, vk::CommandPool pool);
        void SetThreadFun(const vkb::Device&device, void(*threadFun)(vk::CommandBuffer, vk::Format, vk::Format, uint32_t), uint32_t threadCount)noexcept;
        void SetThreadFun(const vkb::Device&device, void(*threadFun)(vk::CommandBuffer, vk::Framebuffer, vk::RenderPass, uint32_t), uint32_t threadCount)noexcept;

        static Renderer& GetInstance() {
            static Renderer instance;// 线程安全的懒汉式
            return instance;
        }
        inline auto&GetSwapchain()const noexcept{
            return mSwapchain;
        }
        inline auto&GetRenderPass()const noexcept{
            return renderPass;
        }
        inline auto&GetDepthImage()noexcept{
            return depthStencil;
        }
        inline auto GetSwapchainSize()const noexcept{
            return mSwapchain.image_count;
        }
        inline vk::Format &GetSurfaceFormat()const noexcept{
            return (vk::Format&)mSwapchain.image_format;
        }
        inline uint32_t GetCurrentFrame()const noexcept{
            return currentFrame;
        }
        inline auto&GetSecondyCommandBuffers()const noexcept{
            return secondaryCommandBuffers;
        }
        inline auto GetSampleCount()const noexcept{
            return sampleCount;
        }
        inline void SetSampleCount(vk::SampleCountFlagBits sampleCount){
            this->sampleCount = sampleCount;
        }
        
        template <typename RecordFunc>
        void executeFrame(vk::Device device, const Queue& vulkanQueue, RecordFunc&& record, void (*recreateSwapchain)(void* userData), void* userData){
            // auto t0 = std::chrono::steady_clock::now();
            VK_CHECK_LOG(device.waitForFences(synchronize[currentFrame].fences, VK_TRUE, UINT64_MAX));
            device.resetFences(synchronize[currentFrame].fences);
            // auto t1 = std::chrono::steady_clock::now();

            if (threadCount > 0){
                std::vector<std::thread> threads(threadCount);
                if(renderPass != VK_NULL_HANDLE){
                    for (uint32_t i = 0; i < threadCount; ++i){
                        threads[i] = std::thread(RenderThreadFun, secondaryCommandBuffers[i], framebuffers[currentFrame], renderPass, i);
                    }
                }
                else{
                    vk::Format swapchainFormat = (vk::Format)mSwapchain.image_format;
                    for (uint32_t i = 0; i < threadCount; ++i){
                        threads[i] = std::thread(RenderingThreadFun, secondaryCommandBuffers[i], swapchainFormat, DEPTH_FORMAT, i);
                    }
                }
                for (uint32_t i = 0; i < threadCount; ++i){
                    threads[i].join();  // 必须等待，因为 primary command buffer 可能引用 secondary
                }
            }

            uint32_t imageIndex;
            vk::Result result = device.acquireNextImageKHR(mSwapchain.swapchain, UINT64_MAX, synchronize[currentFrame].imageAcquired, VK_NULL_HANDLE, &imageIndex);
            // auto t2 = std::chrono::steady_clock::now();
            if (recreateSwapchain && (result == vk::Result::eErrorOutOfDateKHR || result == vk::Result::eSuboptimalKHR)){
                spdlog::info("in function {}: Recreating swapchain", __FUNCTION__);
                recreateSwapchain(userData);

                for (auto& it : synchronize){
                    it.Destroy(device);
                    it.Create(device);
                }
                currentFrame = 0;
                return;
            }
            else if (result != vk::Result::eSuccess){
                VK_CHECK_LOG(result);
            }

            record(commandBuffers[currentFrame], imageIndex);

            vk::PipelineStageFlags waitStages[] = { vk::PipelineStageFlagBits::eColorAttachmentOutput };
            vulkanQueue.graphics.submit(vk::SubmitInfo(synchronize[currentFrame].imageAcquired, waitStages, commandBuffers[currentFrame], synchronize[currentFrame].renderComplete), synchronize[currentFrame].fences);
            // auto t3 = std::chrono::steady_clock::now();
            vk::SwapchainKHR swapchain = mSwapchain.swapchain;
            VK_CHECK_LOG(vulkanQueue.present.presentKHR(vk::PresentInfoKHR(synchronize[currentFrame].renderComplete, swapchain, imageIndex)));
            // auto t4 = std::chrono::steady_clock::now();
            if (recreateSwapchain && (result == vk::Result::eErrorOutOfDateKHR || result == vk::Result::eSuboptimalKHR)){
                recreateSwapchain(userData);
                spdlog::info("in function {}: Swapchain recreated", __FUNCTION__);
                return;
            }
            else if (vk::Result::eSuccess != result){
                VK_CHECK_LOG(result);
            }

            currentFrame = (currentFrame + 1) % mSwapchain.image_count;

            // static double acc[4] = {};
            // static int cnt = 0;
            // auto ms = [](auto a, auto b) {
            //     return std::chrono::duration<double, std::milli>(b - a).count();
            // };
            // acc[0] += ms(t0,t1); acc[1] += ms(t1,t2);
            // acc[2] += ms(t2,t3); acc[3] += ms(t3,t4);

            // if (++cnt == 120) {
            //     double total = acc[0]+acc[1]+acc[2]+acc[3];
            //     spdlog::error("fence {:.2f}  acquire {:.2f}  rec+sub {:.2f}  present {:.2f}  | total {:.2f}ms ({:.0f}fps)",
            //                 acc[0]/120, acc[1]/120, acc[2]/120, acc[3]/120,
            //                 total/120, 120000.0/total);
            //     printf("fence %.2f  acquire %.2f  rec+sub %.2f  present %.2f  | total %.2fms (%.0ffps)\n",
            //                 acc[0]/120, acc[1]/120, acc[2]/120, acc[3]/120,
            //                 total/120, 120000.0/total);

            //     for (auto& v : acc) v = 0;
            //     cnt = 0;
            // }
            // if (++cnt % 60 == 0) {
            //     spdlog::warn("currentFrame={} images={} sync.size={} fence[0]={:p} fence[1]={:p} fence[2]={:p}",
            //                 currentFrame, swapchain.image_count, synchronize.size(),
            //                 (void*)synchronize[0].fences,
            //                 synchronize.size() > 1 ? (void*)synchronize[1].fences : nullptr,
            //                 synchronize.size() > 2 ? (void*)synchronize[2].fences : nullptr);
            // }
        }
    };
}
#endif
