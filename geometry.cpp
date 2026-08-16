#include "geometry.h"
void generateGrid(std::vector<Vertex>&vertices, std::vector<uint16_t>&indices){
    const float offset = 0.1f;
    const int grid_lines = static_cast<int>(1.0f / offset + 0.5f) + 1;
    // const int grid_lines = 6;           // 5段需要6个点
    // const float offset = 1.0f / (grid_lines - 1); // 0.2f
    std::array pos = {
        glm::vec4(-5.0f, -5.0f, -5.0f, -5.0f),  // 0
        glm::vec4(-5.0f, -5.0f,  5.0f, -5.0f),  // 1
        glm::vec4(-5.0f,  5.0f, -5.0f, -5.0f),  // 2
        glm::vec4(-5.0f,  5.0f,  5.0f, -5.0f),  // 3
        glm::vec4( 5.0f, -5.0f, -5.0f, -5.0f),  // 4
        glm::vec4( 5.0f, -5.0f,  5.0f, -5.0f),  // 5
        glm::vec4( 5.0f,  5.0f, -5.0f, -5.0f),  // 6
        glm::vec4( 5.0f,  5.0f,  5.0f, -5.0f),  // 7
        glm::vec4(-5.0f, -5.0f, -5.0f,  5.0f),  // 8
        glm::vec4(-5.0f, -5.0f,  5.0f,  5.0f),  // 9
        glm::vec4(-5.0f,  5.0f, -5.0f,  5.0f),  // 10
        glm::vec4(-5.0f,  5.0f,  5.0f,  5.0f),  // 11
        glm::vec4( 5.0f, -5.0f, -5.0f,  5.0f),  // 12
        glm::vec4( 5.0f, -5.0f,  5.0f,  5.0f),  // 13
        glm::vec4( 5.0f,  5.0f, -5.0f,  5.0f),  // 14
        glm::vec4( 5.0f,  5.0f,  5.0f,  5.0f)   // 15
    };
    auto interpolate = [&](float x, float y, float z, float w) -> glm::vec4 {
        glm::vec4 x0 = glm::mix(pos[0], pos[4], x);
        glm::vec4 x1 = glm::mix(pos[1], pos[5], x);
        glm::vec4 x2 = glm::mix(pos[2], pos[6], x);
        glm::vec4 x3 = glm::mix(pos[3], pos[7], x);
        glm::vec4 x4 = glm::mix(pos[8], pos[12], x);
        glm::vec4 x5 = glm::mix(pos[9], pos[13], x);
        glm::vec4 x6 = glm::mix(pos[10], pos[14], x);
        glm::vec4 x7 = glm::mix(pos[11], pos[15], x);
        
        glm::vec4 y0 = glm::mix(x0, x2, y);
        glm::vec4 y1 = glm::mix(x1, x3, y);
        glm::vec4 y2 = glm::mix(x4, x6, y);
        glm::vec4 y3 = glm::mix(x5, x7, y);
        
        glm::vec4 z0 = glm::mix(y0, y1, z);
        glm::vec4 z1 = glm::mix(y2, y3, z);
        
        return glm::mix(z0, z1, w);
    };
    std::map<std::tuple<int,int,int,int>, int> vertex_map;
    auto get_or_create_vertex = [&](int ix, int iy, int iz, int iw) -> int {
        auto key = std::make_tuple(ix, iy, iz, iw);
        auto it = vertex_map.find(key);
        if (it != vertex_map.end()) return it->second;
        
        float x = ix * offset;
        float y = iy * offset;
        float z = iz * offset;
        float w = iw * offset;
        
        auto point = interpolate(x, y, z, w);
        int idx = vertices.size();
        const glm::vec4 pos = glm::vec4(point.x, point.y, point.z, point.w);
        vertices.push_back(Vertex(pos, glm::vec4(1)));
        vertex_map[key] = idx;
        return idx;
    };

    // 1. X方向线：对于每个(y,z,w)组合，画一条沿X的线
    for (int iw = 0; iw < grid_lines; ++iw) {
        for (int iz = 0; iz < grid_lines; ++iz) {
            for (int iy = 0; iy < grid_lines; ++iy) {
                for (int ix = 0; ix < grid_lines - 1; ++ix) {
                    int i0 = get_or_create_vertex(ix, iy, iz, iw);
                    int i1 = get_or_create_vertex(ix + 1, iy, iz, iw);
                    indices.push_back(i0);
                    indices.push_back(i1);
                }
            }
        }
    }

    // 2. Y方向线：对于每个(x,z,w)组合，画一条沿Y的线
    for (int iw = 0; iw < grid_lines; ++iw) {
        for (int iz = 0; iz < grid_lines; ++iz) {
            for (int ix = 0; ix < grid_lines; ++ix) {
                for (int iy = 0; iy < grid_lines - 1; ++iy) {
                    int i0 = get_or_create_vertex(ix, iy, iz, iw);
                    int i1 = get_or_create_vertex(ix, iy + 1, iz, iw);
                    indices.push_back(i0);
                    indices.push_back(i1);
                }
            }
        }
    }

    // 3. Z方向线：对于每个(x,y,w)组合，画一条沿Z的线
    for (int iw = 0; iw < grid_lines; ++iw) {
        for (int iy = 0; iy < grid_lines; ++iy) {
            for (int ix = 0; ix < grid_lines; ++ix) {
                for (int iz = 0; iz < grid_lines - 1; ++iz) {
                    int i0 = get_or_create_vertex(ix, iy, iz, iw);
                    int i1 = get_or_create_vertex(ix, iy, iz + 1, iw);
                    indices.push_back(i0);
                    indices.push_back(i1);
                }
            }
        }
    }

    for (int iz = 0; iz < grid_lines; ++iz) {
        for (int iy = 0; iy < grid_lines; ++iy) {
            for (int ix = 0; ix < grid_lines; ++ix) {
                for (int iw = 0; iw < grid_lines - 1; ++iw) {
                    int i0 = get_or_create_vertex(ix, iy, iz, iw);
                    int i1 = get_or_create_vertex(ix, iy, iz, iw + 1);
                    indices.push_back(i0);
                    indices.push_back(i1);
                }
            }
        }
    }
}
void Grid::Cleanup(const vulkan::Device&device){
    mGrid.Destroy(device);
}

void Grid::Draw(vk::CommandBuffer command, vk::PipelineLayout layout){
    mGrid.Bind(command);
    mGrid.Draw(command);
}

void Grid::Update(const vulkan::Device&device, vk::Queue graphics, const vulkan::Pool&pool){
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;
    generateGrid(vertices, indices);
    if(!mGrid.IsVaildIndex() || !mGrid.IsVaildVertex()){
        mGrid.CreateIndexBuffer(device, indices.data(), sizeof(uint16_t) * indices.size(), graphics, pool);
        mGrid.CreateVertexBuffer(device, vertices.data(), sizeof(Vertex) * vertices.size(), vertices.size(), graphics, pool);
    }
    else{
        mGrid.UpdateIndexData(device, indices.data(), graphics, pool);
        mGrid.UpdateVertexData(device, vertices.data(), graphics, pool);
    }
}

Tesseract::Tesseract(/* args */){
}

Tesseract::~Tesseract(){
}
void Tesseract::CreateEdge(const vulkan::Device&device, vk::Queue graphics, const vulkan::Pool&pool){
    const std::array vertices = {
        Vertex(glm::vec4(-.5, -.5, -.5, -.5), glm::vec3(0, 0, 1)), // 顶点 0
        Vertex(glm::vec4(.5, -.5, -.5, -.5), glm::vec3(0, 0, 1)), // 顶点 1
        Vertex(glm::vec4(.5,  .5, -.5, -.5), glm::vec3(0, 0, 1)), // 顶点 2
        Vertex(glm::vec4(-.5,  .5, -.5, -.5), glm::vec3(0, 0, 1)), // 顶点 3
        Vertex(glm::vec4(-.5, -.5,  .5, -.5), glm::vec3(0, 0, 1)), // 顶点 4
        Vertex(glm::vec4(.5, -.5,  .5, -.5), glm::vec3(0, 0, 1)), // 顶点 5
        Vertex(glm::vec4(.5,  .5,  .5, -.5), glm::vec3(0, 0, 1)), // 顶点 6
        Vertex(glm::vec4(-.5,  .5,  .5, -.5), glm::vec3(0, 0, 1.5)), // 顶点 7

        Vertex(glm::vec4(-.5, -.5, -.5,  .5), glm::vec3(0, 0, 1)),
        Vertex(glm::vec4(.5, -.5, -.5,  .5), glm::vec3(0, 0, 1)),
        Vertex(glm::vec4(.5,  .5, -.5,  .5), glm::vec3(0, 0, 1)),
        Vertex(glm::vec4(-.5,  .5, -.5,  .5), glm::vec3(0, 0, 1)),
        Vertex(glm::vec4(-.5, -.5,  .5,  .5), glm::vec3(0, 0, 1)),
        Vertex(glm::vec4(.5, -.5,  .5,  .5), glm::vec3(0, 0, 1)),
        Vertex(glm::vec4(.5,  .5,  .5,  .5), glm::vec3(0, 0, 1)),
        Vertex(glm::vec4(-.5,  .5,  .5,  .5), glm::vec3(0, 0, 1))
    };
    const uint16_t indices[] = {
        // 内立方体边 (w=-1层，顶点0-7) - 12条边
        0,1, 1,2, 2,3, 3,0,  // 前面
        4,5, 5,6, 6,7, 7,4,  // 后面  
        0,4, 1,5, 2,6, 3,7,  // 侧面
        
        // 外立方体边 (w=+1层，顶点8-15) - 12条边
        8,9, 9,10, 10,11, 11,8,    // 前面
        12,13, 13,14, 14,15, 15,12, // 后面
        8,12, 9,13, 10,14, 11,15,   // 侧面
        
        // 超边（连接内外）- 8条边
        0,8, 1,9, 2,10, 3,11,   // 前面对应
        4,12, 5,13, 6,14, 7,15  // 后面对应
    };
    if(!mEdge.IsVaildIndex() || !mEdge.IsVaildVertex()){
        mEdge.CreateIndexBuffer(device, indices, sizeof(indices), graphics, pool);
        mEdge.CreateVertexBuffer(device, vertices.data(), sizeof(Vertex) * vertices.size(), vertices.size(), graphics, pool);
    }
    else{
        mEdge.UpdateIndexData(device, indices, graphics, pool);
        mEdge.UpdateVertexData(device, vertices.data(), graphics, pool);
    }
}
void Tesseract::CreateTesseract(const vulkan::Device&device, vk::Queue graphics, const vulkan::Pool&pool){
    const std::array vertices = {
        Vertex(glm::vec4(-.5, -.5, -.5, -.5), glm::vec3(0, 1, 0)), // 顶点 0
        Vertex(glm::vec4(.5, -.5, -.5, -.5), glm::vec3(0, 1, 0)), // 顶点 1
        Vertex(glm::vec4(.5,  .5, -.5, -.5), glm::vec3(0, 1, 0)), // 顶点 2
        Vertex(glm::vec4(-.5,  .5, -.5, -.5), glm::vec3(0, 1, 0)), // 顶点 3
        Vertex(glm::vec4(-.5, -.5,  .5, -.5), glm::vec3(0, .8, 0)), // 顶点 4
        Vertex(glm::vec4(.5, -.5,  .5, -.5), glm::vec3(0, .8, 0)), // 顶点 5
        Vertex(glm::vec4(.5,  .5,  .5, -.5), glm::vec3(0, .8, 0)), // 顶点 6
        Vertex(glm::vec4(-.5,  .5,  .5, -.5), glm::vec3(0, .8, 0)), // 顶点 7

        Vertex(glm::vec4(-.5, -.5, -.5,  .5), glm::vec3(0, .7, 0)),
        Vertex(glm::vec4(.5, -.5, -.5,  .5), glm::vec3(0, .7, 0)),
        Vertex(glm::vec4(.5,  .5, -.5,  .5), glm::vec3(0, .7, 0)),
        Vertex(glm::vec4(-.5,  .5, -.5,  .5), glm::vec3(0, .7, 0)),
        Vertex(glm::vec4(-.5, -.5,  .5,  .5), glm::vec3(0, .6, 0)),
        Vertex(glm::vec4(.5, -.5,  .5,  .5), glm::vec3(0, .6, 0)),
        Vertex(glm::vec4(.5,  .5,  .5,  .5), glm::vec3(0, .6, 0)),
        Vertex(glm::vec4(-.5,  .5,  .5,  .5), glm::vec3(0, .6, 0)),

        Vertex(glm::vec4(-.5, -.5, -.5, -.5), glm::vec3(1, 0, 0)), // 顶点 0
        Vertex(glm::vec4(.5, -.5, -.5, -.5), glm::vec3(1, 0, 0)), // 顶点 1
        Vertex(glm::vec4(.5,  .5, -.5, -.5), glm::vec3(1, 0, 0)), // 顶点 2
        Vertex(glm::vec4(-.5,  .5, -.5, -.5), glm::vec3(1, 0, 0)), // 顶点 3
        Vertex(glm::vec4(-.5, -.5,  .5, -.5), glm::vec3(.8, 0, 0)), // 顶点 4
        Vertex(glm::vec4(.5, -.5,  .5, -.5), glm::vec3(.8, 0, 0)), // 顶点 5
        Vertex(glm::vec4(.5,  .5,  .5, -.5), glm::vec3(.8, 0, 0)), // 顶点 6
        Vertex(glm::vec4(-.5,  .5,  .5, -.5), glm::vec3(.8, 0, 0)), // 顶点 7

        Vertex(glm::vec4(-.5, -.5, -.5,  .5), glm::vec3(.7, 0, 0)),
        Vertex(glm::vec4(.5, -.5, -.5,  .5), glm::vec3(.7, 0, 0)),
        Vertex(glm::vec4(.5,  .5, -.5,  .5), glm::vec3(.7, 0, 0)),
        Vertex(glm::vec4(-.5,  .5, -.5,  .5), glm::vec3(.7, 0, 0)),
        Vertex(glm::vec4(-.5, -.5,  .5,  .5), glm::vec3(.6, 0, 0)),
        Vertex(glm::vec4(.5, -.5,  .5,  .5), glm::vec3(.6, 0, 0)),
        Vertex(glm::vec4(.5,  .5,  .5,  .5), glm::vec3(.6, 0, 0)),
        Vertex(glm::vec4(-.5,  .5,  .5,  .5), glm::vec3(.6, 0, 0)),

        Vertex(glm::vec4(-.5, -.5, -.5, -.5), glm::vec3(.5)), // 顶点 0
        Vertex(glm::vec4(.5, -.5, -.5, -.5), glm::vec3(.5)), // 顶点 1
        Vertex(glm::vec4(.5,  .5, -.5, -.5), glm::vec3(.5)), // 顶点 2
        Vertex(glm::vec4(-.5,  .5, -.5, -.5), glm::vec3(.5)), // 顶点 3
        Vertex(glm::vec4(-.5, -.5,  .5, -.5), glm::vec3(.5)), // 顶点 4
        Vertex(glm::vec4(.5, -.5,  .5, -.5), glm::vec3(.5)), // 顶点 5
        Vertex(glm::vec4(.5,  .5,  .5, -.5), glm::vec3(.5)), // 顶点 6
        Vertex(glm::vec4(-.5,  .5,  .5, -.5), glm::vec3(.5)), // 顶点 7

        Vertex(glm::vec4(-.5, -.5, -.5,  .5), glm::vec3(.45)),
        Vertex(glm::vec4(.5, -.5, -.5,  .5), glm::vec3(.45)),
        Vertex(glm::vec4(.5,  .5, -.5,  .5), glm::vec3(.45)),
        Vertex(glm::vec4(-.5,  .5, -.5,  .5), glm::vec3(.45)),
        Vertex(glm::vec4(-.5, -.5,  .5,  .5), glm::vec3(.45)),
        Vertex(glm::vec4(.5, -.5,  .5,  .5), glm::vec3(.45)),
        Vertex(glm::vec4(.5,  .5,  .5,  .5), glm::vec3(.45)),
        Vertex(glm::vec4(-.5,  .5,  .5,  .5), glm::vec3(.45))
    };
    const uint16_t indices[] = {
        //w = -1(内层)
        // 前(z = -1): 0,1,2,3
        0, 2, 1,  0, 3, 2,
        // 后 (z = +1): 4,5,6,7  
        4, 5, 6,  4, 6, 7,
        // 左 (x = -1): 0,3,7,4
        0, 7, 3,  0, 4, 7,
        // 右 (x = +1): 1,2,6,5
        1, 6, 2,  1, 5, 6,
        // 底 (y = -1): 0,1,5,4
        0, 1, 5,  0, 5, 4,
        // 顶 (y = +1): 3,2,6,7
        3, 2, 6,  3, 6, 7,

        //w = +1(外层)
        // 前 (z = -1): 8,9,10,11
        8, 9, 10,  8, 10, 11,
        // 后 (z = +1): 12,13,14,15
        12, 14, 13,  12, 15, 14,
        // 左 (x = -1): 8,11,15,12
        8, 11, 15,  8, 15, 12,
        // 右 (x = +1): 9,10,14,13
        9, 14, 10,  9, 13, 14,
        // 底 (y = -1): 8,9,13,12
        8, 13, 9,  8, 12, 13,
        // 顶 (y = +1): 11,10,14,15
        11, 10, 14,  11, 14, 15,

        //z = -1(连接前后-内外)
        // 外 (w = -1): 0,1,2,3
        0, 1, 2,  0, 2, 3,
        // 内 (w = +1): 8,9,10,11
        8, 10, 9,  8, 11, 10,
        // 左 (x = -1): 0,3,11,8
        0, 3, 11,  0, 11, 8,
        // 右 (x = +1): 1,2,10,9
        1, 10, 2,  1, 9, 10,
        // 底 (y = -1): 0,1,9,8
        0, 9, 1,  0, 8, 9,
        // 顶 (y = +1): 3,2,10,11
        3, 2, 10,  3, 10, 11,

        //z = +1(连接前后-内外)
        // 外 (w = -1): 4,5,6,7
        4, 6, 5,  4, 7, 6,
        // 内 (w = +1): 12,13,14,15
        12, 13, 14,  12, 14, 15,
        // 左 (x = -1): 4,7,15,12
        4, 15, 7,  4, 12, 15,
        // 右 (x = +1): 5,6,14,13
        5, 14, 6,  5, 13, 14,
        // 底 (y = -1): 4,5,13,12
        4, 13, 5,  4, 12, 13,
        // 顶 (y = +1): 7,6,14,15
        7, 14, 6,  7, 15, 14,

        //y = -1 (连接上下-内外)
        // 外 (w = -1): 0,1,5,4
        0, 5, 1,  0, 4, 5,
        // 内 (w = +1): 8,9,13,12
        8, 9, 13,  8, 13, 12,
        // 前 (z = -1): 0,1,9,8
        0, 1, 9,  0, 9, 8,
        // 后 (z = +1): 4,5,13,12
        4, 13, 5,  4, 12, 13,
        // 左 (x = -1): 0,4,12,8
        0, 4, 12,  0, 12, 8,
        // 右 (x = +1): 1,5,13,9
        1, 13, 5,  1, 9, 13,

        //y = +1 (连接上下-内外)
        // 外 (w = -1): 3,2,6,7
        3, 6, 2,  3, 7, 6,
        // 内 (w = +1): 11,10,14,15
        11, 10, 14,  11, 14, 15,
        // 前 (z = -1): 3,2,10,11
        3, 2, 10,  3, 10, 11,
        // 后 (z = +1): 7,6,14,15
        7, 14, 6,  7, 15, 14,
        // 左 (x = -1): 3,7,15,11
        3, 7, 15,  3, 15, 11,
        // 右 (x = +1): 2,6,14,10
        2, 14, 6,  2, 10, 14,

        //x = -1 (连接左右-内外)
        // 外 (w = -1): 0,3,7,4
        0, 7, 3,  0, 4, 7,
        // 内 (w = +1): 8,11,15,12
        8, 11, 15,  8, 15, 12,
        // 前 (z = -1): 0,3,11,8
        0, 3, 11,  0, 11, 8,
        // 后 (z = +1): 4,7,15,12
        4, 7, 15,  4, 15, 12,
        // 底 (y = -1): 0,4,12,8
        0, 4, 12,  0, 12, 8,
        // 顶 (y = +1): 3,7,15,11
        3, 15, 7,  3, 11, 15,

        //x = +1 (连接左右-内外)
        // 外 (w = -1): 1,2,6,5
        1, 6, 2,  1, 5, 6,
        // 内 (w = +1): 9,10,14,13
        9, 14, 10,  9, 13, 14,
        // 前 (z = -1): 1,2,10,9
        1, 2, 10,  1, 10, 9,
        // 后 (z = +1): 5,6,14,13
        5, 14, 6,  5, 13, 14,
        // 底 (y = -1): 1,5,13,9
        1, 13, 5,  1, 9, 13,
        // 顶 (y = +1): 2,6,14,10
        2, 14, 6,  2, 10, 14
    };
    if(!mTesseract.IsVaildIndex() || !mTesseract.IsVaildVertex()){
        mTesseract.CreateIndexBuffer(device, indices, sizeof(indices), graphics, pool);
        mTesseract.CreateVertexBuffer(device, vertices.data(), sizeof(Vertex) * vertices.size(), vertices.size(), graphics, pool);
    }
    else{
        mTesseract.UpdateIndexData(device, indices, graphics, pool);
        mTesseract.UpdateVertexData(device, vertices.data(), graphics, pool);
    }
}
void Tesseract::Cleanup(const vulkan::Device&device){
    mEdge.Destroy(device);
    mTesseract.Destroy(device);
}

void Tesseract::Draw(vk::CommandBuffer command, vk::PipelineLayout layout){
    mTesseract.Bind(command);
    mTesseract.Draw(command);
}

void Tesseract::DrawEdge(vk::CommandBuffer command, vk::PipelineLayout layout){
    mEdge.Bind(command);
    mEdge.Draw(command);
}

void Tesseract::Update(const vulkan::Device&device, vk::Queue graphics, const vulkan::Pool&pool){
    CreateEdge(device, graphics, pool);
    CreateTesseract(device, graphics, pool);
}