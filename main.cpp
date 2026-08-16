#include <array>
#include <thread>
#include <chrono>
#include <iostream>
#ifdef WIN32
#include <Windows.h>
#include <dbghelp.h>
#pragma comment(lib, "Dbghelp.lib")
#endif
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include "game.h"
#include "Camera.hpp"
#include "transform.hpp"
#include "vulkan/queue.hpp"
#include "vulkan/renderer.hpp"

#include "imgui_impl/glfw.h"
#include "imgui_impl/vulkan.hpp"
#define RESOURCE_PATH "./resource/"
struct ImGuiInput{
    struct{
        bool custom = false;
    }rotateMode;
    float fps;
    bool doubleRotate;
};
struct PushConstant{
    glm::mat4 model;
    glm::mat4 projection;
};
struct MVP_UBO{
    float view[5][5];
    // float model[5][5];
    float projection[5][5];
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
vulkan::Pool g_VulkanPool;
vulkan::Queue g_VulkanQueue;
vulkan::Device g_VulkanDevice;
vulkan::Renderer g_VulkanRenderer;

uint32_t g_WindowWidth, g_WindowHeight;

// Camera4D g_Camera;
Camera g_Camera3d(6);

std::vector<vk::DescriptorSet>g_Sets;
vk::PipelineLayout g_PipelineLayout;
std::array<vk::DescriptorSetLayout, 2>g_SetLayouts;

vulkan::pipeline::Cache g_PipelineCache;

vulkan::Buffer g_MvpUbo;

GraphicsPipeline g_Pipeline;

std::shared_ptr<spdlog::logger>g_Logger = spdlog::basic_logger_mt("logger", "logs/global.logs.txt");

mglm::vec4 g_CameraPos = mglm::vec4(0, 0, 0, 5);

Game g_Game;

vulkan::ImGui g_ImGui;

std::array<ImGuiPlaneInput, 2>g_Plane;

glm::vec3 g_MousePos;
ImGuiInput g_ImGuiInput;

vulkan::Primitive g_CoordinateSystem;

bool g_AllowInputFunction;
void UpdateUniform(const vulkan::Device&device){
    const mglm::mat5 projection = mglm::ortho(-1, 1, -1, 1, -1, 1, -1, 1);
    const mglm::mat5 model = mglm::rotate(mglm::mat5(1.0f), glm::radians(g_Plane[0].angle), g_Plane[0].plane, glm::radians(g_Plane[1].angle), g_Plane[1].plane);
    mglm::vec4 up = mglm::vec4(0, 1, 0, 0);
    if(mglm::dot(g_CameraPos, up) > 1e-6f){
        up = mglm::getOrthogonal(mglm::normalize(g_CameraPos));
    }
    const mglm::mat5 view = mglm::lookAt(g_CameraPos, mglm::vec4(0), up);
    // const mglm::mat5 view = g_Camera.GetViewMatrix();
    MVP_UBO ubo;
    memcpy(ubo.view, view.data, sizeof(float) * 25);
    // memcpy(ubo.model, model.data, sizeof(float) * 25);
    memcpy(ubo.projection, projection.data, sizeof(float) * 25);

    g_MvpUbo.UpdateData(device, &ubo);
    g_Game.UpdateUniform(device, model);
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
                UpdateUniform(g_VulkanDevice);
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
        UpdateUniform(g_VulkanDevice);
    }
    if(ImGui::SliderFloat("平面二角度", &g_Plane[1].angle, 0, 360)){
        if(g_ImGuiInput.doubleRotate){
            g_Plane[0].angle = g_Plane[1].angle;
        }
        UpdateUniform(g_VulkanDevice);
    }
}
void NewGame(){
    g_Game.ResetMap();
    g_Game.ClearMapType();
    if(g_Game.GetGameMode() == GameMode::Loop){
        g_Game.RandTarget();
    }
    UpdateUniform(g_VulkanDevice);
}
void UpdateImGui(vk::CommandBuffer command){
    ImGui_ImplGlfw_NewFrame();
    static bool bLocal = true, bLoop;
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
                    UpdateUniform(g_VulkanDevice);
                    g_AllowInputFunction = true;
                }
                ImGui::EndMenu();
            }
            if(ImGui::MenuItem("新游戏")){
                NewGame();
            }
            if(ImGui::MenuItem("重置")){
                g_Game.ClearMapType();
                UpdateUniform(g_VulkanDevice);
            }
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("旋转")){
            ImGui::MenuItem("自定义", nullptr, &g_ImGuiInput.rotateMode.custom);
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
            error = g_Game.SetFunction(g_VulkanDevice, functionString, g_VulkanQueue.graphics, g_VulkanPool);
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
            UpdateUniform(g_VulkanDevice);
        }
        ImGui::EndDisabled();
        ImGui::SeparatorText("四维旋转");
        ShowRotate();
    }
    ImGui::End();
    ImGui::Render();
    ImDrawData *draw_data = ImGui::GetDrawData();
    const bool isMinimized = (draw_data->DisplaySize.x <=.0f || draw_data->DisplaySize.y <= .0f);
    if(!isMinimized)g_ImGui.RenderDrawData(command, draw_data);
}

void CreateMVPUBO(const vulkan::Device&device){
    g_MvpUbo.Create(device, sizeof(MVP_UBO), vk::BufferUsageFlagBits::eStorageBuffer, vma::MemoryUsage::eCpuToGpu, true);
    UpdateUniform(device);
    std::vector bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eVertex)
    };
    vulkan::framework::UpdateDescriptorSets(device, bindings, {g_MvpUbo}, {}, g_Sets[1]);
}
glm::uvec2 calculateViewport(uint32_t windowWidth, uint32_t windowHeight, vk::Extent2D& exent) {
    const float targetAspect = 1.0f;

    glm::uvec2 offset = glm::uvec2(0);
    exent.width = windowWidth;
    exent.height = windowHeight;
    const float windowAspect = (float)windowWidth / (float)windowHeight;

    if (windowAspect > targetAspect) {
        exent.height = windowHeight;
        exent.width = static_cast<int>(windowHeight * targetAspect);
        offset.x = (windowWidth - exent.width) / 2;
    }
    else {
        exent.width = windowWidth;
        exent.height = static_cast<int>(windowWidth / targetAspect);
        offset.y = (windowHeight - exent.height) / 2;
    }
    return offset;
}
void updateViewport(vk::CommandBuffer command, uint32_t windowWidth, uint32_t windowHeight) {
    vk::Extent2D extent;
    auto offset = calculateViewport(windowWidth, windowHeight, extent);
    command.setScissor(0, vulkan::pipeline::initializers::scissor(extent.width, extent.height, offset.x, offset.y));
    command.setViewport(0, vulkan::pipeline::initializers::viewport(extent.width, extent.height, offset.x, offset.y));
}
void Draw(vk::CommandBuffer command, const vk::Pipeline *pipeline, uint32_t count){
    PushConstant pc;
    pc.model = glm::mat4(1.0f);
    const float distance = mglm::distance(g_CameraPos, mglm::vec4(0));
    pc.projection = glm::ortho(-distance, distance, -distance, distance, -distance * 10, distance * 10);
    pc.projection[1][1] *= -1;

    updateViewport(command, g_WindowWidth, g_WindowHeight);

    command.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline[1]);
    command.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, g_PipelineLayout, 0, g_Sets, {});
    command.pushConstants(g_PipelineLayout, vk::ShaderStageFlagBits::eVertex, 0, sizeof(PushConstant), &pc);

    g_Game.DrawGrid(command, g_PipelineLayout);
    command.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline[0]);
    //需要一个四维方框来决定超立方体的位置(那种使用line模式绘制的超立方体)
    //遍历函数值和判断超立方体内部
    g_Game.Draw(command, g_PipelineLayout);
    command.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline[1]);
    g_CoordinateSystem.Bind(command);
    g_CoordinateSystem.Draw(command);
    if(g_Game.GetGameMode() == GameMode::Local){
        g_Game.DrawEdge(command, g_PipelineLayout);
    }
}
void RecordCommand(vk::CommandBuffer command, vulkan::Image&color, vulkan::Image&depth){
    vulkan::framework::BeginCommands(command, vk::CommandBufferUsageFlagBits::eOneTimeSubmit);
    //g_PickingTexture.DrawToOffscreen(command, Draw);
    vulkan::framework::BeginRendering(command, {&color}, depth, {g_WindowWidth, g_WindowHeight});

    std::array pipeline = { g_Pipeline.fill, g_Pipeline.line };
    Draw(command, pipeline.data(), pipeline.size());

    UpdateImGui(command);

    vulkan::framework::EndRendering(command, color);
    command.end();
}
void RecordCommand(vk::CommandBuffer command, vk::Framebuffer frame, vk::RenderPass renderPass){
    vulkan::framework::BeginCommands(command, vk::CommandBufferUsageFlagBits::eOneTimeSubmit);
    // g_PickingTexture.DrawToOffscreen(command, Draw);
    vulkan::framework::BeginRenderPass(command, frame, renderPass, {g_WindowWidth, g_WindowHeight});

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
            UpdateUniform(g_VulkanDevice);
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
        g_Camera3d.UpdateUniform(g_VulkanDevice);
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
    //     PixelInfo info = g_PickingTexture.ReadPixel(g_VulkanDevice, glm::dvec2(xpos, ypos), g_VulkanQueue.graphics, g_VulkanPool);
    //     printf("info: %f, %f, %f\n", info.outColor.x, info.outColor.y, info.outColor.z);
    // }
}
void DestroyGraphicsPipeline(vk::Device device){
    device.destroyPipeline(g_Pipeline.fill);
    device.destroyPipeline(g_Pipeline.line);
    device.destroyPipelineLayout(g_PipelineLayout);
}
void CreatePipelineLayout(vk::Device device){
    std::array setlayout = { g_SetLayouts[0], g_SetLayouts[1], g_Game.GetDestriptorSetLayout() };
    vk::PipelineLayoutCreateInfo pipelineLayoutInfo = vulkan::pipeline::initializers::pipelineLayoutCreateInfo(setlayout.size(), 1);
    vk::PushConstantRange pushConstantRange = vulkan::pipeline::initializers::pushConstantRange(vk::ShaderStageFlagBits::eVertex, sizeof(PushConstant), 0);
    pipelineLayoutInfo.pSetLayouts = setlayout.data();
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;
    g_PipelineLayout = device.createPipelineLayout(pipelineLayoutInfo);
}
void CreateGraphicsPipeline(vk::Device device, VkPipelineLayout layout){
    vk::PipelineVertexInputStateCreateInfo inputState{};
    std::array<vk::PipelineShaderStageCreateInfo,2> shaderStages;
    auto bindingDescriptions = Vertex::inputBindingDescription(0);
    auto attributeDescriptions = Vertex::inputAttributeDescriptions(0);
    vk::PipelineViewportStateCreateInfo viewportState = vulkan::pipeline::initializers::pipelineViewportStateCreateInfo(1, 1);
    vk::GraphicsPipelineCreateInfo info = vulkan::pipeline::initializers::pipelineCreateInfo(layout, g_VulkanRenderer.GetRenderPass());
    const vk::ColorComponentFlags colorWriteMask = vk::ColorComponentFlagBits::eR| vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
    vk::PipelineColorBlendAttachmentState blendAttachmentState = vulkan::pipeline::initializers::pipelineColorBlendAttachmentState(colorWriteMask, vk::False);
    vk::PipelineColorBlendStateCreateInfo colorBlendState = vulkan::pipeline::initializers::pipelineColorBlendStateCreateInfo(1, &blendAttachmentState);
    vk::PipelineMultisampleStateCreateInfo multisampleState = vulkan::pipeline::initializers::pipelineMultisampleStateCreateInfo(vk::SampleCountFlagBits::e1);
    vk::PipelineDepthStencilStateCreateInfo depthStencilState = vulkan::pipeline::initializers::pipelineDepthStencilStateCreateInfo(vk::True, vk::True, vk::CompareOp::eLessOrEqual);
    vk::PipelineInputAssemblyStateCreateInfo inputAssemblyState = vulkan::pipeline::initializers::pipelineInputAssemblyStateCreateInfo(vk::PrimitiveTopology::eTriangleList, vk::False);
    vk::PipelineRasterizationStateCreateInfo rasterizationState = vulkan::pipeline::initializers::pipelineRasterizationStateCreateInfo(vk::PolygonMode::eFill, vk::CullModeFlagBits::eNone, vk::FrontFace::eCounterClockwise);
    std::array<vk::DynamicState, 2> dynamicStateEnables = { vk::DynamicState::eViewport, vk::DynamicState::eScissor };
    vk::PipelineDynamicStateCreateInfo dynamicState = vulkan::pipeline::initializers::pipelineDynamicStateCreateInfo(dynamicStateEnables.data(), static_cast<uint32_t>(dynamicStateEnables.size()));

    inputState.sType =  vk::StructureType::ePipelineVertexInputStateCreateInfo;
    inputState.vertexBindingDescriptionCount = 1;
    inputState.pVertexBindingDescriptions = &bindingDescriptions;
    inputState.pVertexAttributeDescriptions = attributeDescriptions.data();
    inputState.vertexAttributeDescriptionCount = attributeDescriptions.size();
    shaderStages[0] = vulkan::pipeline::tools::loadShader(device, RESOURCE_PATH"shaders/base.vert.spv", vk::ShaderStageFlagBits::eVertex);
    shaderStages[1] = vulkan::pipeline::tools::loadShader(device, RESOURCE_PATH"shaders/base.frag.spv", vk::ShaderStageFlagBits::eFragment);
    vk::PipelineRenderingCreateInfo renderingInfo;
    if(g_VulkanDevice.IsEnableDynamicRendering()){
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachmentFormats = &g_VulkanRenderer.GetSurfaceFormat();
        renderingInfo.depthAttachmentFormat = g_VulkanRenderer.GetDepthImage().GetFormat();
        info.pNext = &renderingInfo;    
    }
    info.pStages = shaderStages.data();
    info.stageCount = shaderStages.size();

    info.pVertexInputState = &inputState;
    info.pDynamicState = &dynamicState;
    info.pViewportState = &viewportState;
    info.pColorBlendState = &colorBlendState;
    info.pMultisampleState = &multisampleState;
    info.pDepthStencilState = &depthStencilState;
    info.pInputAssemblyState = &inputAssemblyState;
    info.pRasterizationState = &rasterizationState;
    auto result = device.createGraphicsPipeline(g_PipelineCache, info);
    if(result.result == vk::Result::eSuccess){        
        g_Pipeline.fill = result.value;
    }
    inputAssemblyState.primitiveRestartEnable = vk::False;
    inputAssemblyState.topology = vk::PrimitiveTopology::eLineList;
    result = device.createGraphicsPipeline(g_PipelineCache, info);
    if(result.result == vk::Result::eSuccess){
        g_Pipeline.line = result.value;
    }
    device.destroyShaderModule(shaderStages[0].module);
    device.destroyShaderModule(shaderStages[1].module);
}
void CreateCoordinateSystem(const vulkan::Device&device){
    std::vector<Vertex> vertices;
    Vertex v;
    v.color = glm::vec3(0, 5, 0);
    v.pos = glm::vec4(0, -5, 0, 0);
    vertices.push_back(v);
    v.pos = glm::vec4(0, 5, 0, 0);
    vertices.push_back(v);

    v.color = glm::vec3(5, 0, 0);
    v.pos = glm::vec4(-5, 0, 0, 0);
    vertices.push_back(v);
    v.pos = glm::vec4(5, 0, 0, 0);
    vertices.push_back(v);

    v.color = glm::vec4(0, 0, 5, 0);
    v.pos = glm::vec4(0, 0, -5, 0);
    vertices.push_back(v);
    v.pos = glm::vec4(0, 0, 5, 0);
    vertices.push_back(v);

    v.color = glm::vec3(1, 1, 0);
    v.pos = glm::vec4(0, 0, 0, -5);//w轴必须在某种视角下才能看到
    vertices.push_back(v);
    v.pos = glm::vec4(0, 0, 0, 5);
    vertices.push_back(v);
    if(!g_CoordinateSystem.IsVaildIndex() || !g_CoordinateSystem.IsVaildVertex()){
        g_CoordinateSystem.CreateVertexBuffer(device, vertices.data(), sizeof(Vertex) * vertices.size(), vertices.size(), g_VulkanQueue.graphics, g_VulkanPool);
    }
    else{
        g_CoordinateSystem.UpdateVertexData(device, vertices.data(), g_VulkanQueue.graphics, g_VulkanPool);
    }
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

    SetupDescriptorSetLayout(g_VulkanDevice);
    

    CreateCoordinateSystem(g_VulkanDevice);

    g_PipelineCache.Create(g_VulkanDevice, "GraphicsPipelineCache");

    g_Game.SetBanCount(1);
    g_Game.SetMarksCount(1);
    g_Game.Setup(g_VulkanDevice, g_VulkanQueue.graphics, g_VulkanPool);

    g_Sets = g_VulkanPool.AllocateDescriptorSets(g_VulkanDevice, {g_SetLayouts[0], g_SetLayouts[1]});

    CreateMVPUBO(g_VulkanDevice);

    CreatePipelineLayout(g_VulkanDevice);
    CreateGraphicsPipeline(g_VulkanDevice, g_PipelineLayout);

    g_Camera3d.CreateUniform(g_VulkanDevice);
    g_Camera3d.UpdateUniform(g_VulkanDevice);

    std::vector bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex)
    };
    std::vector mvp_bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eVertex)
    };
    vulkan::framework::UpdateDescriptorSets(g_VulkanDevice, bindings, { g_Camera3d.GetUniform() }, {}, g_Sets[0]);
    vulkan::framework::UpdateDescriptorSets(g_VulkanDevice, mvp_bindings, { g_MvpUbo }, {}, g_Sets[1]);

    //imgui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO&io = ImGui::GetIO();
    io.ConfigNavCursorVisibleAlways = true;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForVulkan(window, true);
    g_ImGui.Setup(g_VulkanDevice, g_VulkanPool);
    g_ImGui.CreateFont(RESOURCE_PATH"fonts/SourceHanSerifCN-Bold.otf", g_VulkanQueue.graphics, g_VulkanPool);
    g_ImGui.CreatePipeline(g_VulkanRenderer.GetSurfaceFormat(), g_VulkanRenderer.GetDepthImage().GetFormat(), g_VulkanRenderer.GetRenderPass(), g_PipelineCache);
}
void Cleanup(const vulkan::Device&device){
    vk::Device dev = device;
    for (size_t i = 0; i < g_SetLayouts.size(); i++){    
        dev.destroyDescriptorSetLayout(g_SetLayouts[i]);
    }
    ImGui_ImplGlfw_Shutdown();
    g_ImGui.Cleanup();
    DestroyGraphicsPipeline(device);
    g_PipelineCache.Destroy(device, "GraphicsPipelineCache");
    g_Camera3d.DestroyUniform(device);
}
void RecreateSwapchain(void *userData){
    GLFWwindow* window = (GLFWwindow*)userData;
    int32_t width, height;
    do{
        glfwGetFramebufferSize(window, &width, &height);
        glfwWaitEvents();
    }while(width <= 0 || height <= 0);
    g_VulkanDevice.waitIdle();
    g_WindowWidth = width;
    g_WindowHeight = height;
    //想不调用vkDeviceWaitIdle重建交换链也行, 在重新创建交换链时, VkSwapchainCreateInfoKHR的结构体中oldSwapChain设置为原来的交换链
    g_VulkanRenderer.CleanupSwapchain();
    g_VulkanRenderer.CreateSwapchain(g_WindowWidth, g_WindowHeight);
    g_VulkanRenderer.CreateDepthImage();
    if(!g_VulkanDevice.IsEnableDynamicRendering()){
        g_VulkanRenderer.CreateFrameBuffer();
    }
}
void proccessInput(GLFWwindow *window){
    //该用按键吧wsad鼠标的四个方向，qe鼠标的上下移动，但只+=
}
void display(GLFWwindow* window){
    g_VulkanDevice.waitIdle();
    if(g_VulkanDevice.IsEnableDynamicRendering()){
        g_VulkanRenderer.DynamicRendering(g_VulkanDevice, g_VulkanQueue, RecordCommand, RecreateSwapchain, window);
    }
    else{
        g_VulkanRenderer.Render(g_VulkanDevice, g_VulkanQueue, RecordCommand, RecreateSwapchain, window);
    }
}
bool SelectPhysicalDevice(vk::PhysicalDevice physicalDevice){
    vk::PhysicalDeviceProperties physicalDeviceProperties = physicalDevice.getProperties();
    return physicalDeviceProperties.deviceType == vk::PhysicalDeviceType::eIntegratedGpu;
}
void SetupVulkan(GLFWwindow *window){
    uint32_t count;
    const char** instanceExtension = glfwGetRequiredInstanceExtensions(&count);
    std::vector<const char*> extensions(instanceExtension, instanceExtension + count);
#ifndef NDEBUG
    g_VulkanDevice.EnableValidation();
#endif
    g_VulkanDevice.CreateInstance(extensions);
    if(!g_VulkanDevice.SelectPhysicalDevice(SelectPhysicalDevice)){
        spdlog::error("No suitable graphics card!");
        glfwSetWindowShouldClose(window, true);
        return;
    }
    g_VulkanDevice.EnableDynamicRendering();
    VkSurfaceKHR surface;
    glfwCreateWindowSurface(g_VulkanDevice.GetInstance(), window, nullptr, &surface);
    g_VulkanRenderer.SetSurface(surface);
    //版本较低时, 需要开启设备扩展:VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME
    g_VulkanDevice.CreateDevice(g_VulkanRenderer.GetSurface());
    g_VulkanDevice.CreateAllocator();
    g_VulkanPool.CreatePool(g_VulkanDevice, 10, vk::CommandPoolCreateFlagBits::eTransient | vk::CommandPoolCreateFlagBits::eResetCommandBuffer);
    g_VulkanRenderer.Setup(g_VulkanDevice, g_WindowWidth, g_WindowHeight, g_VulkanPool);
    g_VulkanQueue.CreateQueue(g_VulkanDevice, g_VulkanRenderer.GetSurface());
    const char *deviceType;
    vk::PhysicalDeviceProperties physicalDeviceProperties = g_VulkanDevice.GetPhysicalDeviceProperties();
    switch (physicalDeviceProperties.deviceType){
    case vk::PhysicalDeviceType::eCpu:
        deviceType = "CPU";
        break;
    case vk::PhysicalDeviceType::eDiscreteGpu:
        deviceType = "DISCRETE GPU";
        break;
    case vk::PhysicalDeviceType::eIntegratedGpu:
        deviceType = "INTEGRATED GPU";
        break;
    case vk::PhysicalDeviceType::eVirtualGpu:
        deviceType = "VIRTUAL GPU";
        break;
    default:
        deviceType = "OTHER";
        break;
    }
	printf("gpu name:%s, gpu type:%s\n", physicalDeviceProperties.deviceName, deviceType);
    spdlog::info("API version: {}.{}.{} (raw 0x{:08X})", VK_API_VERSION_MAJOR(physicalDeviceProperties.apiVersion), VK_API_VERSION_MINOR(physicalDeviceProperties.apiVersion), VK_API_VERSION_PATCH(physicalDeviceProperties.apiVersion),physicalDeviceProperties.apiVersion);
    spdlog::info("device type:{}, device name:{}", deviceType, physicalDeviceProperties.deviceName.data());
}
void CleanupVulkan(){
    g_VulkanPool.Cleanup(g_VulkanDevice);

    g_VulkanRenderer.Cleanup();

    g_VulkanDevice.Cleanup();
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
    g_WindowWidth = std::min(screenSize.x, screenSize.y) * .75;
    g_WindowHeight = g_WindowWidth;
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow* window = glfwCreateWindow(g_WindowWidth, g_WindowHeight, "demo", NULL, NULL);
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

    g_VulkanDevice.waitIdle();
    Cleanup(g_VulkanDevice);
    CleanupVulkan();
    spdlog::shutdown();
    return 0;
}