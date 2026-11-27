#include <array>
#include <thread>
#include <chrono>
#include <iostream>
#ifdef WIN32
#include <Windows.h>
#include <dbghelp.h>
#pragma comment(lib, "Dbghelp.lib")
#endif
#include "volk/volk.h"
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include "game.h"
#include "Camera.hpp"
#include "transform.hpp"
#include "vulkan/pool.hpp"
#include "vulkan/queue.hpp"
#include "vulkan/pipeline.hpp"
#include "vulkan/renderer.hpp"

#include "imgui_impl/glfw.h"
#include "imgui_impl/vulkan.hpp"

#include <spdlog/sinks/basic_file_sink.h>
#define RESOURCE_PATH "./resource/"
struct ImGuiInput{
    struct{
        bool custom = false;
    }rotateMode;
    float fps;
    bool doubleRotate;
    bool function_fill = true;
    bool showChessboard = true;
};
struct MVP_UBO{
    mglm::mat5 view;
    mglm::mat5 projection;
};
struct GraphicsPipeline{
    vk::Pipeline fill, line;
};
struct ImGuiPlaneInput{
    float angle;
    std::string splane;
    mglm::plane plane;
    ImGuiPlaneInput(){
    }
    ImGuiPlaneInput(const std::string&splane){
        this->splane = splane;
    }
};
vkb::Device g_Device;
VkSurfaceKHR g_Surface;
vkb::Instance g_Instance;
vulkan::Pool g_VulkanPool;
vma::Allocator g_Allocator;
vulkan::Queue g_Queue;

auto&g_Renderer = vulkan::Renderer::GetInstance();


vk::Extent2D g_Window;

// Camera4D g_Camera;
Camera g_Camera3d(5.5);

std::vector<vk::DescriptorSet>g_Sets;
vk::PipelineLayout g_PipelineLayout;
std::array<vk::DescriptorSetLayout, 2>g_SetLayouts;

vk::PipelineCache g_PipelineCache;

vulkan::Buffer g_MvpUbo;

GraphicsPipeline g_Pipeline;

std::shared_ptr<spdlog::logger>g_Logger = spdlog::basic_logger_mt("logger", "logs/global.logs.txt");

mglm::vec4 g_CameraPos = mglm::vec4(0, 0, 0, 5);

Game g_Game;

vulkan::ImGui g_ImGui;

std::array<ImGuiPlaneInput, 2>g_Plane;

glm::vec3 g_MousePos;
ImGuiInput g_ImGuiInput;

vulkan::Mesh g_CoordinateSystem;

bool g_AllowInputFunction;
void UpdateUniform(vma::Allocator allocator){
    const mglm::mat5 model = mglm::rotate(mglm::mat5(1.0f), glm::radians(g_Plane[0].angle), g_Plane[0].plane, glm::radians(g_Plane[1].angle), g_Plane[1].plane);
    mglm::vec4 up = mglm::vec4(0, 1, 0, 0);
    if(mglm::dot(g_CameraPos, up) > 1e-6f){
        up = mglm::getOrthogonal(mglm::normalize(g_CameraPos));
    }
    //const mglm::mat5 view = mglm::lookAt(g_CameraPos, mglm::vec4(0), up);
    MVP_UBO ubo;
    ubo.view = mglm::lookAt(g_CameraPos, mglm::vec4(0), up);
    ubo.projection = mglm::ortho(-1, 1, -1, 1, -1, 1, -1, 1);
    //memcpy(ubo.view, view.data, sizeof(float) * 25);
    //// memcpy(ubo.model, model.data, sizeof(float) * 25);
    //memcpy(ubo.projection, projection.data, sizeof(float) * 25);

    g_MvpUbo.update(allocator, &ubo);
}
void SetPlane(const std::string&splane){
    if(splane == "XY"){
        g_Plane[0].plane = mglm::planes::xy;
        g_Plane[1].plane = mglm::getOrthogonalPlane(g_Plane[0].plane);
    }
    else if(splane == "XZ"){
        g_Plane[0].plane = mglm::planes::xz;
        g_Plane[1].plane = mglm::getOrthogonalPlane(g_Plane[0].plane);
    }
    else if(splane == "YZ"){
        g_Plane[0].plane = mglm::planes::yz;
        g_Plane[1].plane = mglm::getOrthogonalPlane(g_Plane[0].plane);
    }
    else if(splane == "XW"){
        g_Plane[0].plane = mglm::planes::xw;
        g_Plane[1].plane = mglm::getOrthogonalPlane(g_Plane[0].plane);
    }
    else if(splane == "YW"){
        g_Plane[0].plane = mglm::planes::yw;
        g_Plane[1].plane = mglm::getOrthogonalPlane(g_Plane[0].plane);
    }
    else if(splane == "ZW"){
        g_Plane[0].plane = mglm::planes::zw;
        g_Plane[1].plane = mglm::getOrthogonalPlane(g_Plane[0].plane);
    }
}
const char *GetPlaneString(const mglm::plane&plane){
    std::string strPlane;
    if(mglm::abs(plane.u) == mglm::vec4(1, 0, 0, 0)){
        strPlane += "X";
    }
    if(mglm::abs(plane.u) == mglm::vec4(0, 1, 0, 0)){
        strPlane += "Y";
    }
    if(mglm::abs(plane.u) == mglm::vec4(0, 0, 1, 0)){
        strPlane += "Z";
    }
    if(mglm::abs(plane.u) == mglm::vec4(0, 0, 0, 1)){
        strPlane += "W";
    }
    if(mglm::abs(plane.v) == mglm::vec4(1, 0, 0, 0)){
        strPlane += "X";
    }
    if(mglm::abs(plane.v) == mglm::vec4(0, 1, 0, 0)){
        strPlane += "Y";
    }
    if(mglm::abs(plane.v) == mglm::vec4(0, 0, 1, 0)){
        strPlane += "Z";
    }
    if(mglm::abs(plane.v) == mglm::vec4(0, 0, 0, 1)){
        strPlane += "W";
    }
    return strPlane.c_str();
}
void ShowPlaneCombo(const char *lable){
    const std::vector<std::string> currentItems = { "XY", "XZ", "YZ", "XW", "YW", "ZW" };
    static std::string plane = currentItems[0];
    if(ImGui::BeginCombo(lable, plane.c_str())){
        for (auto currentPlane = currentItems.begin(); currentPlane != currentItems.end(); ++currentPlane){
            bool is_selected = plane == *currentPlane;
            if (ImGui::Selectable(currentPlane->c_str(), is_selected)){
                plane = *currentPlane;
                UpdateUniform(g_Allocator);
                break;
            }
        }
        ImGui::EndCombo();
    }
    SetPlane(plane);
}
void ShowRotate(){
    if(g_ImGuiInput.rotateMode.custom){
        static float planeVec[][4] = { {g_Plane[0].plane.u.x, g_Plane[0].plane.u.y, g_Plane[0].plane.u.z, g_Plane[0].plane.u.w}, {g_Plane[0].plane.v.x, g_Plane[0].plane.v.y, g_Plane[0].plane.v.z, g_Plane[0].plane.v.w} };
        planeVec[0][0] = g_Plane[0].plane.u.x;
        planeVec[0][1] = g_Plane[0].plane.u.y;
        planeVec[0][2] = g_Plane[0].plane.u.z;
        planeVec[0][3] = g_Plane[0].plane.u.w;

        planeVec[1][0] = g_Plane[1].plane.v.x;
        planeVec[1][1] = g_Plane[1].plane.v.y;
        planeVec[1][2] = g_Plane[1].plane.v.z;
        planeVec[1][3] = g_Plane[1].plane.v.w;            
        ImGui::Text("平面一");
        if(ImGui::InputFloat4("u", planeVec[0])){
            g_Plane[0].plane.u = mglm::vec4(planeVec[0][0], planeVec[0][1], planeVec[0][2], planeVec[0][3]);
        }
        ImGui::SameLine();
        if(ImGui::Button("获取v")){
            g_Plane[0].plane.v = mglm::getOrthogonal(g_Plane[0].plane.u);
            planeVec[1][0] = g_Plane[0].plane.v.x;
            planeVec[1][1] = g_Plane[0].plane.v.y;
            planeVec[1][2] = g_Plane[0].plane.v.z;
            planeVec[1][3] = g_Plane[0].plane.v.w;
        }
        if(ImGui::InputFloat4("v", planeVec[1])){
            g_Plane[0].plane.v = mglm::vec4(planeVec[1][0], planeVec[1][1], planeVec[1][2], planeVec[1][3]);
        }
        ImGui::SameLine();
        if(ImGui::Button("获取u")){
            g_Plane[0].plane.u = mglm::getOrthogonal(g_Plane[0].plane.v);
            planeVec[0][0] = g_Plane[1].plane.v.x;
            planeVec[0][1] = g_Plane[1].plane.v.y;
            planeVec[0][2] = g_Plane[1].plane.v.z;
            planeVec[0][3] = g_Plane[1].plane.v.w;
        }
        ImGui::Text("两个向量的点乘:%f", mglm::dot(g_Plane[0].plane.u, g_Plane[0].plane.v));
        ImGui::Text("平面二:\nu:%f, %f, %f, %f\nv:%f, %f, %f, %f", g_Plane[1].plane.u.x, g_Plane[1].plane.u.y, g_Plane[1].plane.u.z, g_Plane[1].plane.u.w, g_Plane[1].plane.v.x, g_Plane[1].plane.v.y, g_Plane[1].plane.v.z, g_Plane[1].plane.v.w);
        if(ImGui::Button("获取平面二")){
            g_Plane[1].plane = mglm::getOrthogonalPlane(g_Plane[0].plane);
        }
    }
    else{
        ShowPlaneCombo("平面一");
        ImGui::SameLine();
        ImGui::Text("平面二:%s", GetPlaneString(g_Plane[1].plane));
    }
    ImGui::Checkbox("双旋转", &g_ImGuiInput.doubleRotate);
    if(ImGui::SliderFloat("平面一角度", &g_Plane[0].angle, 0, 360)){
        if(g_ImGuiInput.doubleRotate){
            g_Plane[1].angle = g_Plane[0].angle;
        }
        UpdateUniform(g_Allocator);
    }
    if(ImGui::SliderFloat("平面二角度", &g_Plane[1].angle, 0, 360)){
        if(g_ImGuiInput.doubleRotate){
            g_Plane[0].angle = g_Plane[1].angle;
        }
        UpdateUniform(g_Allocator);
    }
}
void NewGame(){
    g_Game.ResetMap();
    g_Game.ClearMapType();
    if(g_Game.GetGameMode() == GameMode::Loop){
        g_Game.RandTarget();
    }
    UpdateUniform(g_Allocator);
}
bool ShowHelpUI(){
    bool bContinue = true;
    if(ImGui::Begin("帮助")){
        ImGui::Text("游戏简介");
        ImGui::Text("\t《复变函数棋》是一款基于复变函数图像的策略游戏。\n\t你需要输入一个复变函数 f(z)，使其图像（即四维空间中的点集 (z,f(z))）恰好穿过所有目标点，同时避开所有禁区点。");
        ImGui::Text("游戏模式");
        ImGui::Text("\t1. 本地模式(双人同屏)");
        ImGui::Text("\t\t玩法:两位玩家轮流扮演“出题者”与“解题者”。");
        ImGui::Text("\t\t1:第一轮:玩家A先设置目标点和禁区点, 玩家B随后输入函数;");
        ImGui::Text("\t\t2:第二轮:双方角色互换(游戏不强制交换，你可以一直设置题目让对方解答）。");
        ImGui::Text("\t操作说明");
        ImGui::Text("\t\t使用屏幕上的选择框来放置点。选择框可在四维空间中移动, 四个维度分别为:");
        ImGui::Text("\t\t\t定义域实轴:W(前)/S(后)");
        ImGui::Text("\t\t\t定义域虚轴:Q(上)/E(下)");
        ImGui::Text("\t\t\t值域实轴:A(左)/D(右)");
        ImGui::Text("\t\t\t值域虚轴:Z(超侧)/C(超侧)");
        ImGui::Text("\t\t放置点:按下Enter键。\n\t\t放置顺序:必须先放置完所有目标点, 然后才能开始放置禁区点。");
        ImGui::Text("\t2.闯关模式(单人)");
        ImGui::Text("\t\t\t玩法:由AI自动生成目标点和禁区点, 玩家负责输入复变函数, 使函数图像满足规则。");
        ImGui::Text("\t\t\t操作:本模式下无需键盘操作, 直接用鼠标或触控输入函数即可。");
        ImGui::Text("技巧与提示");
        ImGui::Text("\t视觉错觉:游戏采用正交投影(4D→3D→2D), 因此屏幕上看到的图像可能产生视觉误差——有时函数图像看似穿过目标点了, 但实际没有穿过。");
        ImGui::Text("\t验证方法:旋转摄像机, 从不同角度观察。如果在任意视角下, 函数图像都有一部分与目标点重叠(相交), 则说明两者确实相交。禁区点的判断同理。");
        ImGui::Text("\t建议在输入函数后多旋转视角进行确认, 避免误判。");
        if(ImGui::Button("关闭")){
            bContinue = false;
        }
    }
    ImGui::End();
    return bContinue;
}
void UpdateImGui(vk::CommandBuffer command){
    ImGui_ImplGlfw_NewFrame();
    static bool bLocal = true, bLoop, bShowHelpUI;
    ImGui::NewFrame();
    if(ImGui::BeginMainMenuBar()){
        if(ImGui::BeginMenu("游戏")){
            if(ImGui::BeginMenu("模式")){
                if(ImGui::MenuItem("本地", nullptr, &bLocal)){
                    bLoop = false;
                    g_Game.ResetMap();
                    g_Game.ClearMapType();
                    g_Game.SetGameMode(GameMode::Local);
                }
                if(ImGui::MenuItem("闯关", nullptr, &bLoop)){
                    bLocal = false;
                    g_Game.ResetMap();
                    g_Game.ClearMapType();
                    g_Game.SetGameMode(GameMode::Loop);
                    g_Game.RandTarget();
                    UpdateUniform(g_Allocator);
                    g_AllowInputFunction = true;
                }
                ImGui::EndMenu();
            }
            if(ImGui::MenuItem("新游戏")){
                NewGame();
            }
            if(ImGui::MenuItem("重置")){
                g_Game.ClearMapType();
                UpdateUniform(g_Allocator);
            }
            if(ImGui::MenuItem("帮助")){
                bShowHelpUI = true;
            }
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("旋转")){
            ImGui::MenuItem("自定义", nullptr, &g_ImGuiInput.rotateMode.custom);
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("棋盘")){
            ImGui::MenuItem("隐藏", nullptr, &g_ImGuiInput.showChessboard);
            if(ImGui::BeginMenu("函数")){
                ImGui::MenuItem("填充", nullptr, &g_ImGuiInput.function_fill);
                ImGui::EndMenu();
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
    if(ImGui::Begin("复变函数棋")){
        static int32_t iDone;
        static std::string error;
        static char functionString[MAXBYTE];
        const int CELLS_PER_DIM = MAP_WIDTH;
        const float GRID_TOTAL_SIZE = 10.0f;
        const float cubeSize = GRID_TOTAL_SIZE / CELLS_PER_DIM;
        const float offset = (CELLS_PER_DIM - 1) / 2.0f * cubeSize;
        auto selectPos = g_Game.GetSelectPos();
        auto marksPos = g_Game.GetMarksPos(), banPos = g_Game.GetBanPos();
        ImGui::Text("fps:%f", g_ImGuiInput.fps);
        if(iDone == 0){
            ImGui::Text("the function does not pass through all target points.");
        }
        else if(iDone == -1){
            ImGui::Text("the function passes through at least one forbidden point.");
        }
        for (size_t i = 0; i < marksPos.size(); i++){
            ImGui::Text("target pos %d:%f, %f, %f, %f", i, marksPos[i].x + offset, marksPos[i].y + offset, marksPos[i].z + offset, marksPos[i].w + offset);
        }
        for (size_t i = 0; i < banPos.size(); i++){
            ImGui::Text("ban pos %d:%f, %f, %f, %f", i, banPos[i].x + offset, banPos[i].y + offset, banPos[i].z + offset, banPos[i].w + offset);
        }
        ImGui::Text("select pos:%d, %d, %d, %d", selectPos.x, selectPos.y, selectPos.z, selectPos.w);
        ImGui::BeginDisabled(!g_AllowInputFunction);
        ImGui::InputText("复变函数", functionString, MAXBYTE);
        ImGui::Text("%s", error.c_str());
        if(ImGui::Button("确定")){
            error = g_Game.SetFunction(g_Device.device, g_Allocator, functionString, g_Queue.graphics, g_VulkanPool.command);
            iDone = g_Game.Done();
        }
        ImGui::EndDisabled();
        ImGui::BeginDisabled(iDone != 1);
        if(ImGui::Button("下一关")){
            if(g_Game.Next()){
                iDone = false;
                g_AllowInputFunction = false;
                if(g_Game.GetGameMode() == GameMode::Loop){
                    g_Game.RandTarget();
                    g_AllowInputFunction = true;
                }
            }
            else{
                NewGame();
            }
            UpdateUniform(g_Allocator);
        }
        ImGui::EndDisabled();
        ImGui::SeparatorText("四维旋转");
        ShowRotate();
    }
    ImGui::End();
    if(bShowHelpUI){
        bShowHelpUI = ShowHelpUI();
    }
    ImGui::Render();
    ImDrawData *draw_data = ImGui::GetDrawData();
    const bool isMinimized = (draw_data->DisplaySize.x <=.0f || draw_data->DisplaySize.y <= .0f);
    if(!isMinimized)g_ImGui.RenderDrawData(command, g_Allocator, draw_data);
}
void CreateMVPUBO(vk::Device device, vma::Allocator allocator) {
    vulkan::BufferBuilder builder(allocator, sizeof(MVP_UBO), vk::BufferUsageFlagBits::eStorageBuffer);
    g_MvpUbo =builder.enable_keep_mapped().set_memory_usage(vma::MemoryUsage::eCpuToGpu).build();
    UpdateUniform(allocator);
    std::vector bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eVertex)
    };
    vulkan::framework::UpdateDescriptorSets(device, bindings, { g_MvpUbo }, {}, g_Sets[1]);
}
vk::Offset2D calculateViewport(const vk::Extent2D& windowSize, vk::Extent2D& exent) {
    const float targetAspect = 1.0f;

    vk::Offset2D offset;
    exent.width = windowSize.width;
    exent.height = windowSize.height;
    const float windowAspect = (float)windowSize.width / (float)windowSize.height;

    if (windowAspect > targetAspect) {
        exent.height = windowSize.height;
        exent.width = static_cast<int>(windowSize.height * targetAspect);
        offset.x = (windowSize.width - exent.width) / 2;
    }
    else {
        exent.width = windowSize.width;
        exent.height = static_cast<int>(windowSize.width / targetAspect);
        offset.y = (windowSize.height - exent.height) / 2;
    }
    return offset;
}
void updateViewport(vk::CommandBuffer command, const vk::Extent2D& windowSize) {
    vk::Extent2D extent;
    auto offset = calculateViewport(windowSize, extent);
    command.setScissor(0, vk::Rect2D(offset, extent));
    command.setViewport(0, vk::Viewport(offset.x, offset.y, extent.width, extent.height, 0, 1.0f));
}
void Draw(vk::CommandBuffer command, const vk::Pipeline *pipeline, uint32_t count){
    PushConstant pc;
    pc.model = mglm::rotate(mglm::mat5(1.0f), glm::radians(g_Plane[0].angle), g_Plane[0].plane, glm::radians(g_Plane[1].angle), g_Plane[1].plane);
    updateViewport(command, g_Window);

    command.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline[1]);
    command.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, g_PipelineLayout, 0, g_Sets, {});
    command.pushConstants(g_PipelineLayout, vk::ShaderStageFlagBits::eVertex, 0, sizeof(PushConstant), &pc);

    if(g_ImGuiInput.showChessboard)g_Game.DrawGrid(command);
    
    command.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline[0]);
    g_Game.DrawMarks(command, g_PipelineLayout, pc.model);

    command.pushConstants(g_PipelineLayout, vk::ShaderStageFlagBits::eVertex, 0, sizeof(PushConstant), &pc);
    command.bindPipeline(vk::PipelineBindPoint::eGraphics, g_ImGuiInput.function_fill?pipeline[0]:pipeline[1]);
    g_Game.DrawFunction(command);
    command.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline[1]);
    g_CoordinateSystem.bind(command);
    g_CoordinateSystem.draw(command);
    if(g_Game.GetGameMode() == GameMode::Local){
        g_Game.DrawEdge(command, g_PipelineLayout, pc.model);
    }
}

void RecordCommand(vk::CommandBuffer command, vulkan::Image&swapchain, vulkan::Image&multiSampled, vulkan::Image&depth){
    command.begin(vk::CommandBufferBeginInfo(vk::CommandBufferUsageFlagBits::eOneTimeSubmit));
    vulkan::framework::BeginRendering(command, swapchain, depth, g_Window);

    std::array pipeline = { g_Pipeline.fill, g_Pipeline.line };
    Draw(command, pipeline.data(), pipeline.size());

    UpdateImGui(command);

    vulkan::framework::EndRendering(command, swapchain);
    command.end();
}
void RecordCommand(vk::CommandBuffer command, vk::Framebuffer frame, vk::RenderPass renderPass){
    command.begin(vk::CommandBufferBeginInfo(vk::CommandBufferUsageFlagBits::eOneTimeSubmit));
    // g_PickingTexture.DrawToOffscreen(command, Draw);
    vulkan::framework::BeginRenderPass(command, frame, renderPass, g_Window);

    std::array pipeline = { g_Pipeline.fill, g_Pipeline.line };
    Draw(command, pipeline.data(), pipeline.size());

    UpdateImGui(command);

    command.endRenderPass();
    command.end();
}
void keybutton(GLFWwindow *window, int key, int scancode, [[maybe_unused]]int action, [[maybe_unused]]int mods){
    if(action == GLFW_RELEASE){
        if(g_Game.GetGameMode() == GameMode::Local){
            if(key == GLFW_KEY_ENTER){
                g_Game.SetMap();
                g_AllowInputFunction = g_Game.Ready();
            }
            else if(key == GLFW_KEY_W){
                g_Game.MoveSelect(0, 0, 1, 0);
            }
            else if(key == GLFW_KEY_S){
                g_Game.MoveSelect(0, 0, -1, 0);
            }
            else if(key == GLFW_KEY_A){
                g_Game.MoveSelect(-1, 0, 0, 0);
            }
            else if(key == GLFW_KEY_D){
                g_Game.MoveSelect(1, 0, 0, 0);
            }
            else if(key == GLFW_KEY_Q){
                g_Game.MoveSelect(0, -1, 0, 0);
            }
            else if(key == GLFW_KEY_E){
                g_Game.MoveSelect(0, 1, 0, 0);
            }
            else if(key == GLFW_KEY_Z){
                g_Game.MoveSelect(0, 0, 0, -1);
            }
            else if(key == GLFW_KEY_C){
                g_Game.MoveSelect(0, 0, 0, 1);
            }
            UpdateUniform(g_Allocator);
        }
    }
}
void mousecursor(GLFWwindow *window, double xpos, double ypos, double zpos){
    // static double lastX = xpos, lastY = ypos, lastZ = zpos;
    // double dx = xpos - lastX;
    // double dy = ypos - lastY;
    // double dz = zpos - lastZ;
    // lastX = xpos; lastY = ypos; lastZ = zpos;
    // const float sens = 0.003f;
    // if (dx > 0) {
    //     g_Camera.Rotate(mglm::planes::xy,  dx * sens);
    // } else if (dx < 0) {
    //     g_Camera.Rotate(mglm::planes::xz, -dx * sens);
    // }

    // // dy 方向：上 → YZ，下 → XW
    // if (dy > 0) {
    //     g_Camera.Rotate(mglm::planes::yz,  dy * sens);
    // } else if (dy < 0) {
    //     g_Camera.Rotate(mglm::planes::xw, -dy * sens);
    // }

    // // dz 方向：前 → YW，后 → ZW
    // if (dz > 0) {
    //     g_Camera.Rotate(mglm::planes::yw,  dz * sens);
    // } else if (dz < 0) {
    //     g_Camera.Rotate(mglm::planes::zw, -dz * sens);
    // }
    // // mglm::mat5 invView = inverse(g_Camera.GetViewMatrix());
    // // mglm::vec4 s = mglm::vec4(invView[0][0], invView[1][0], invView[2][0], invView[3][0]); // 右
    // // mglm::vec4 u = mglm::vec4(invView[0][1], invView[1][1], invView[2][1], invView[3][1]); // 上
    // // mglm::vec4 f = normalize(g_Camera.target - g_Camera.eye); // 视线方向

    // // const float sens = 0.003f;

    // // // 三个动态平面：s-u, s-f, u-f
    // // mglm::Plane planeSU(s, u);
    // // mglm::Plane planeSF(s, f);
    // // mglm::Plane planeUF(u, f);

    // // // 绕目标点公转（pivot = target）
    // // g_Camera.Rotate(planeSU, dx * sens);
    // // g_Camera.Rotate(planeSF, dy * sens);
    // // g_Camera.Rotate(planeUF, dz * sens);
    // UpdateUniform(g_VulkanDevice);
}

void mousecursor(GLFWwindow *window, double xpos, double ypos){
    if(GLFW_PRESS == glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT)){
        glm::vec2 currentMouse = glm::vec2(xpos, ypos);
        //注意Y轴反转
        glm::vec2 offset = currentMouse - glm::vec2(g_MousePos);
        g_MousePos = glm::vec3(currentMouse, g_MousePos.z);
        g_Camera3d.ProcessMouseMovement(offset.x, offset.y);
        g_Camera3d.UpdateUniform(g_Allocator);
    }
    // else if(GLFW_PRESS == glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT)){
    //     mousecursor(window, xpos, ypos, g_MousePos.z);
    // }
}
void mousescroll(GLFWwindow *window, double xoffset, double yoffset){;
    // g_MousePos.z += yoffset * 10;
    // g_MousePos.z = std::clamp(g_MousePos.z, 0.0f, (float)std::min(g_WindowWidth, g_WindowHeight));
    // mousecursor(window, g_MousePos.x, g_MousePos.y, g_MousePos.z);
}
void mousebutton(GLFWwindow *window,int button,int action,int mods){
    double xpos, ypos;
    //重新点下去的时候，没法同时获得z坐标，但理论上应该必须同时获得才行
    glfwGetCursorPos(window, &xpos, &ypos);
    if(action == GLFW_PRESS){
        //没办法，往z轴的移动确实可以改用滚轮之类的其他键
        //但单击呢?
        if(button == GLFW_MOUSE_BUTTON_RIGHT || button == GLFW_MOUSE_BUTTON_LEFT){
            g_MousePos = glm::vec3(xpos, ypos, g_MousePos.z);
        }
        bool ctrl = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS;
        if(ctrl)
            g_MousePos.z = std::min(xpos, ypos);
    }
    // if(action == GLFW_RELEASE && button == GLFW_MOUSE_BUTTON_LEFT){
    //     PixelInfo info = g_PickingTexture.ReadPixel(g_VulkanDevice, glm::dvec2(xpos, ypos), g_Queue.graphics, g_VulkanPool);
    //     printf("info: %f, %f, %f\n", info.outColor.x, info.outColor.y, info.outColor.z);
    // }
}
void framebuffersizefun(GLFWwindow* window, int width, int height) {
    vkDeviceWaitIdle(g_Device);
    g_Window.width = width;
    g_Window.height = height;
    g_Renderer.RecreateSwapchain(g_Device, g_Allocator, g_Window);
}
void DestroyGraphicsPipeline(vk::Device device){
    device.destroyPipeline(g_Pipeline.fill);
    device.destroyPipeline(g_Pipeline.line);
    device.destroyPipelineLayout(g_PipelineLayout);
}
void CreatePipelineLayout(vk::Device device){
    std::array setlayouts = { g_SetLayouts[0], g_SetLayouts[1] };
    auto pushConstantRange = vk::PushConstantRange(vk::ShaderStageFlagBits::eVertex, 0, sizeof(PushConstant));
    g_PipelineLayout = device.createPipelineLayout(vk::PipelineLayoutCreateInfo({}, setlayouts, pushConstantRange));
}
void CreateGraphicsPipeline(vk::Device device, VkPipelineLayout layout){
    vulkan::PipelineBuilder builder(device, layout, g_PipelineCache);
    auto attributeDescriptions = Vertex::inputAttributeDescriptions(0);
    for (size_t i = 0; i < attributeDescriptions.size(); i++){
        builder.add_vert_input_attribute(attributeDescriptions[i].location, attributeDescriptions[i].format, attributeDescriptions[i].offset);
    }
    auto result = builder.enable_depth_test(vk::CompareOp::eLessOrEqual)
        .set_render_pass(g_Renderer.GetRenderPass())
        .enable_dynamic_rendering(g_Renderer.GetSurfaceFormat(), DEPTH_FORMAT)
        // .set_cull_mode(vk::CullModeFlagBits::eBack)
        .set_topology(vk::PrimitiveTopology::eLineList)
        .add_dynamic_state(vk::DynamicState::eViewport).add_dynamic_state(vk::DynamicState::eScissor)
        .add_vertex_input_binding(0, sizeof(Vertex))
        .add_vertex_shader(RESOURCE_PATH"shaders/base.vert.spv")
        .add_fragment_shader(RESOURCE_PATH"shaders/base.frag.spv").build();
    if(result.result == vk::Result::eSuccess){
        g_Pipeline.line = result.value;
    }
    else{
        VK_CHECK(result.result);
        VK_CHECK_LOG(result.result);
    }

    result = builder.set_topology(vk::PrimitiveTopology::eTriangleList)
        .add_vertex_shader(RESOURCE_PATH"shaders/base.vert.spv")
        .add_fragment_shader(RESOURCE_PATH"shaders/base.frag.spv").build();
    if(result.result == vk::Result::eSuccess){
        g_Pipeline.fill = result.value;
    }
    else{
        VK_CHECK(result.result);
        VK_CHECK_LOG(result.result);
    }
}
void PushAxis(const glm::vec4&axis, std::vector<Vertex>&vertices){
    Vertex v;
    const glm::vec4 origin = glm::vec4(0);
    if(axis.w){
        v.color = glm::vec3(5, 0, 5);
    }
    else{
        v.color = glm::vec3(axis);
    }
    v.pos = axis;
    vertices.push_back(v);
    v.pos = origin;
    vertices.push_back(v);

    v.color = v.color / 10.0f;
    vertices.push_back(v);
    v.pos = axis * -1.0f;
    vertices.push_back(v);
}
void CreateCoordinateSystem(vk::Device device, vma::Allocator allocator){
    std::vector<Vertex> vertices;
    PushAxis(glm::vec4(5, 0, 0, 0), vertices);
    PushAxis(glm::vec4(0, 5, 0, 0), vertices);
    PushAxis(glm::vec4(0, 0, 5, 0), vertices);
    PushAxis(glm::vec4(0, 0, 0, 5), vertices);
    if(g_CoordinateSystem.index == VK_NULL_HANDLE || g_CoordinateSystem.vertex == VK_NULL_HANDLE){
        vulkan::MeshBuilder builder(allocator, sizeof(Vertex) * vertices.size());
        g_CoordinateSystem = builder.add_transfer_usage_flags().set_vertex_count(vertices.size()).build();
    }
    g_CoordinateSystem.vertex.update(device, allocator, vertices.data(), g_Queue.graphics, g_VulkanPool.command);
}
void SetupDescriptorSetLayout(vk::Device device){
    std::array bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex)
    };
    g_SetLayouts[0] = device.createDescriptorSetLayout(vk::DescriptorSetLayoutCreateInfo({}, bindings));
    std::array vp_bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eVertex)
    };
    g_SetLayouts[1] = device.createDescriptorSetLayout(vk::DescriptorSetLayoutCreateInfo({}, vp_bindings));
}
void Setup(GLFWwindow *window){
    glfwSetKeyCallback(window, keybutton);
    glfwSetScrollCallback(window, mousescroll);
    glfwSetCursorPosCallback(window, mousecursor);
    glfwSetMouseButtonCallback(window, mousebutton);
    glfwSetFramebufferSizeCallback(window, framebuffersizefun);

    SetupDescriptorSetLayout(g_Device.device);
    
    CreateCoordinateSystem(g_Device.device, g_Allocator);

    vulkan::PipelineCacheBuilder builder(g_Device.device);
    g_PipelineCache = builder.set_cache_file("GraphicsPipelineCache").build();

    g_Game.SetBanCount(1);
    g_Game.SetMarksCount(1);
    g_Game.Setup(g_Device, g_Allocator, g_Queue.graphics, g_VulkanPool);

    vk::Device device = g_Device.device;
    g_Sets = device.allocateDescriptorSets(vk::DescriptorSetAllocateInfo(g_VulkanPool.descriptor, g_SetLayouts));


    CreateMVPUBO(g_Device.device, g_Allocator);

    CreatePipelineLayout(g_Device.device);
    CreateGraphicsPipeline(g_Device.device, g_PipelineLayout);

    g_Camera3d.CreateUniform(g_Allocator);
    g_Camera3d.UpdateUniform(g_Allocator);

    std::vector bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex)
    };
    std::vector mvp_bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eVertex)
    };
    vulkan::framework::UpdateDescriptorSets(g_Device.device, bindings, { g_Camera3d.GetUniform() }, g_Sets[0]);
    vulkan::framework::UpdateDescriptorSets(g_Device.device, mvp_bindings, { g_MvpUbo }, g_Sets[1]);

    //imgui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO&io = ImGui::GetIO();
    io.ConfigNavCursorVisibleAlways = true;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForVulkan(window, true);
    g_ImGui.Setup(g_Device.device, g_Renderer.GetSwapchainSize(), g_VulkanPool.descriptor);
    g_ImGui.CreateFont(g_Device.device, g_Allocator, RESOURCE_PATH"fonts/SourceHanSerifCN-Bold.otf", g_Queue.graphics, g_VulkanPool.command);
    g_ImGui.CreatePipeline(g_Device.device, g_Renderer.GetSurfaceFormat(), g_Renderer.GetDepthImage().format, g_Renderer.GetRenderPass(), g_PipelineCache);
}
void Cleanup(vk::Device device, vma::Allocator allocator){
    vk::Device dev = device;
    for (size_t i = 0; i < g_SetLayouts.size(); i++){    
        dev.destroyDescriptorSetLayout(g_SetLayouts[i]);
    }
    ImGui_ImplGlfw_Shutdown();
    g_ImGui.Cleanup(device, allocator);
    g_Game.Cleanup(device, allocator);
    g_CoordinateSystem.destroy(allocator);
    DestroyGraphicsPipeline(device);
    allocator.destroyBuffer(g_MvpUbo.buffer, g_MvpUbo.allocation);
    vulkan::destroy_pipeline_cache(device, g_PipelineCache, "GraphicsPipelineCache");
    g_Camera3d.DestroyUniform(allocator);
}
void RecreateSwapchain(void *userData){
    GLFWwindow* window = (GLFWwindow*)userData;
    int32_t width, height;
    do{
        glfwGetFramebufferSize(window, &width, &height);
        glfwWaitEvents();
    }while(width <= 0 || height <= 0);
    vkDeviceWaitIdle(g_Device);
    g_Window.width = width;
    g_Window.height = height;
    g_Renderer.RecreateSwapchain(g_Device, g_Allocator, g_Window);
}
void proccessInput(GLFWwindow *window){
    //该用按键吧wsad鼠标的四个方向，qe鼠标的上下移动，但只+=
}
void display(GLFWwindow* window){
    if(g_Device.physical_device.is_extension_present(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)){
        g_Renderer.Rendering(g_Device.device, g_Queue, RecordCommand, RecreateSwapchain, window);
    }
    else{
        g_Renderer.Render(g_Device.device, g_Queue, RecordCommand, RecreateSwapchain, window);
    }
}
bool SelectPhysicalDevice(vk::PhysicalDevice physicalDevice){
    vk::PhysicalDeviceProperties physicalDeviceProperties = physicalDevice.getProperties();
    return physicalDeviceProperties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu;
    //return physicalDeviceProperties.deviceType == vk::PhysicalDeviceType::eIntegratedGpu;
}
bool SetupVulkan(GLFWwindow *window){
    if (volkInitialize() != VK_SUCCESS){
        spdlog::error("Cannot load Vulkan loader.");
        return false;
    }
    VULKAN_HPP_DEFAULT_DISPATCHER.init(vkGetInstanceProcAddr);
    vkb::InstanceBuilder builder;
    const uint32_t minimum_instance_version = VK_MAKE_VERSION(1, 3, 0), minimum_api_version = VK_API_VERSION_1_3;
#ifdef NDEBUG
    auto inst_ret = builder.set_minimum_instance_version(minimum_instance_version).set_app_name("Demo").build();
#else
    auto inst_ret = builder.set_minimum_instance_version(minimum_instance_version).set_app_name("Demo").request_validation_layers().use_default_debug_messenger().build();
#endif
    if (!inst_ret) {
        spdlog::error("Failed to create Vulkan instance. Error:{}", inst_ret.error().message());
        return false;
    }
    g_Instance = inst_ret.value();
    volkLoadInstance(g_Instance);
    glfwCreateWindowSurface(g_Instance, window, nullptr, &g_Surface);

    vkb::PhysicalDeviceSelector selector{ g_Instance };
    auto phys_ret = selector.set_surface(g_Surface)
                        .set_minimum_version(minimum_api_version)
                        .add_required_extension(VK_KHR_SWAPCHAIN_EXTENSION_NAME)
                        .set_required_features_13({.dynamicRendering = true}).select();
    if (!phys_ret) {
        spdlog::error("Failed to select Vulkan Physical Device. Error:{}", phys_ret.error().message());
        if (phys_ret.error() == vkb::PhysicalDeviceError::no_suitable_device) {
            const auto& detailed_reasons = phys_ret.detailed_failure_reasons();
            if (!detailed_reasons.empty()) {
                spdlog::error("GPU Selection failure reasons:");
                for (const std::string& reason : detailed_reasons) {
                    spdlog::error("{} ", reason);
                }
            }
        }
        return false;
    }

    vkb::DeviceBuilder device_builder{ phys_ret.value() };
    auto dev_ret = device_builder.build();
    if (!dev_ret) {
        spdlog::error("Failed to create Vulkan device. Error:{}", dev_ret.error().message());
        return false;
    }
    g_Device = dev_ret.value();
    volkLoadDevice(g_Device);
    VULKAN_HPP_DEFAULT_DISPATCHER.init(g_Instance.instance, vkGetInstanceProcAddr, g_Device.device, vkGetDeviceProcAddr);

    vma::VulkanFunctions vmaFns;
    vma::AllocatorCreateInfo ci{};
    ci.device         = g_Device;
    ci.instance       = g_Instance;
    ci.pVulkanFunctions = &vmaFns;
    ci.physicalDevice = g_Device.physical_device;
    ci.vulkanApiVersion = minimum_api_version;
    vk::Result vmaRes = vma::importVulkanFunctionsFromVolk(&ci, &vmaFns);
    if (vmaRes != vk::Result::eSuccess) {
        spdlog::error("VMA: import functions from volk failed");
        return false;
    }
    g_Allocator = vma::createAllocator(ci);

    auto queue_ret = g_Device.get_queue(vkb::QueueType::graphics);
    if (!queue_ret) {
        spdlog::error("Failed to get graphics queue. Error:{}", queue_ret.error().message());
        return false;
    }
    g_Queue.present = queue_ret.value();
    g_Queue.graphics = queue_ret.value();
    
    vk::Device device = g_Device.device;
    g_VulkanPool.command = device.createCommandPool(vk::CommandPoolCreateInfo(vk::CommandPoolCreateFlagBits::eResetCommandBuffer|vk::CommandPoolCreateFlagBits::eTransient));
    std::vector<vk::DescriptorPoolSize> descriptorPoolSize = {
        { vk::DescriptorType::eCombinedImageSampler, 2 },
        { vk::DescriptorType::eUniformBuffer, 2 },
        { vk::DescriptorType::eStorageBuffer, 1 },
    };
    //maxSets为描述符布局数量
    g_VulkanPool.descriptor = device.createDescriptorPool(vk::DescriptorPoolCreateInfo({}, 7, descriptorPoolSize));

    g_Renderer.Setup(g_Device, g_Allocator, g_Window, g_VulkanPool.command);
    
    vk::PhysicalDevice physicalDevice = g_Device.physical_device.physical_device;
    auto props = physicalDevice.getProperties();
	printf("gpu name:%s, gpu type:%s\n", props.deviceName.data(), vk::to_string(props.deviceType).c_str());

    spdlog::info("GPU: {} ({})", props.deviceName.data(), vk::to_string(props.deviceType));
    spdlog::info("API: {}.{}.{}", VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion));
    return true;
}
void CleanupVulkan(){
    vkDestroyCommandPool(g_Device, g_VulkanPool.command, VK_NULL_HANDLE);
    vkDestroyDescriptorPool(g_Device, g_VulkanPool.descriptor, VK_NULL_HANDLE);

    g_Renderer.Cleanup(g_Device.device, g_Allocator);

    g_Allocator.destroy();

    vkDestroySurfaceKHR(g_Instance.instance, g_Surface, VK_NULL_HANDLE);

    vkb::destroy_device(g_Device);
    vkb::destroy_instance(g_Instance);
}
glm::uvec2 GetScreenSize(){
    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(primary);
    return glm::uvec2(mode->width, mode->height);
}
double calculateFPS(double updateInterval = 1.0) {
    static int frameCount = 0;
    static double accumulatedTime = 0.0;
    static double lastFPS = 0.0;
    static auto lastTime = std::chrono::high_resolution_clock::now();

    auto now = std::chrono::high_resolution_clock::now();
    double delta = std::chrono::duration<double>(now - lastTime).count();
    lastTime = now;

    frameCount++;
    accumulatedTime += delta;

    if (accumulatedTime >= updateInterval) {
        lastFPS = frameCount / accumulatedTime;
        frameCount = 0;
        accumulatedTime = 0.0;
    }

    return lastFPS;
}
#ifdef _WIN32
LONG WINAPI MyExceptionFilter(EXCEPTION_POINTERS *ep) {
    HANDLE hFile = CreateFileA("crash.dmp", GENERIC_WRITE, 0, NULL,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION mdei;
        mdei.ThreadId          = GetCurrentThreadId();
        mdei.ExceptionPointers = ep;
        mdei.ClientPointers    = FALSE;
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(),
                          hFile, MiniDumpWithFullMemory, &mdei, NULL, NULL);
        CloseHandle(hFile);
    }
    return EXCEPTION_EXECUTE_HANDLER; // 让程序终止
}
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
#else
int main()
#endif
{
#ifdef WIN32
    SetUnhandledExceptionFilter(MyExceptionFilter);
#endif
    g_Logger->flush_on(spdlog::level::err);
#ifdef NDEBUG
#ifdef WIN32
    srand(time(nullptr));
#else
    srandom(time(nullptr));
#endif
    spdlog::set_level(spdlog::level::info);
#else
    spdlog::set_level(spdlog::level::debug);
#endif // NDEBUG
    spdlog::set_default_logger(g_Logger);
    if (GLFW_FALSE == glfwInit()) {
        const char* desc = nullptr;
        int err = glfwGetError(&desc);
        printf("glfwInit failed, code=%d, desc = %s\n", err, desc ? desc : "(null)");
        spdlog::error("glfwInit failed, code={:#x}, desc ={}", err, desc ? desc : "(null)");
        return -1;
    }
    auto screenSize = GetScreenSize();
    g_Window.width = std::min(screenSize.x, screenSize.y) * .75;
    g_Window.height = g_Window.width;
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow* window = glfwCreateWindow(g_Window.width, g_Window.height, "demo", NULL, NULL);
    if (!glfwVulkanSupported()){
        const char* desc = nullptr;
        int err = glfwGetError(&desc);
        printf("GLFW: Vulkan Not Supported, Error Code=%d, desc = %s\n", err, desc ? desc : "(null)");
        spdlog::error("GLFW: Vulkan Not Supported, Error Code={:#x}, desc = {}", err, desc ? desc : "(null)");
        return -1;
    }
    SetupVulkan(window);
    Setup(window);

    const double targetFrameTime = 1.0 / 60.0; // 目标帧时间（例如60 FPS）
    auto previousTime = std::chrono::high_resolution_clock::now();
    while (!glfwWindowShouldClose(window)) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        double elapsedTime = std::chrono::duration<double>(currentTime - previousTime).count();

        if (elapsedTime < targetFrameTime) {
            double sleepTime = (targetFrameTime - elapsedTime) * 1000;
            std::this_thread::sleep_for(std::chrono::milliseconds((int)sleepTime));
        }

        previousTime = std::chrono::high_resolution_clock::now();
        proccessInput(window);
        glfwPollEvents();

        display(window);

        g_ImGuiInput.fps = calculateFPS();
    }
	glfwTerminate();

    vkDeviceWaitIdle(g_Device);
    Cleanup(g_Device.device, g_Allocator);
    CleanupVulkan();
    spdlog::shutdown();
    return 0;
}