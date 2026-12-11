# Vulkan-Example-Program-with-IMGUI-
## 说明
1. 该仓库存储的是vulkan程序的使用示例，按照官方教程写的。只有源代码，没有工程文件，也没有任何构建脚本！
2. 配置方法需要自行安装vulkanSDK,添加GLFW工程和IMGUI工程，如果你不需要音频功能可以把Audio和audio_decoder的相关文件移除，这是一个可选的功能！如果你想使用音频功能，需要下载并添加OpenAL-soft的代码头文件，以及它的动态链接库
3. 当前的代码功能只是绘制一个简单的三角形，以及一个IMGUI的示例窗口
4. 注意src_glsl文件中的compile_script.bat文件中的命令需要把着色器编译程序根据你的vulkanSDK安装路径修改,当前脚本的代码如下面所示
```bat
"D:\program1\VulkanSDK1.4x\Bin\glslc.exe" simple_shader.vert -o "../cache/simple_shader.vert.spv"
"D:\program1\VulkanSDK1.4x\Bin\glslc.exe" simple_shader.frag -o "../cache/simple_shader.frag.spv"
pause
```
## 文件说明
1. cache存放管线缓存以及编译好的着色器二进制文件
2. src是c++源码
3. src_glsl是着色器glsl源码
## 大致工程结构
```
---Sadbox project
| |
| ---Library
|   |
|   ---VulkanSDK
|   ---OpenAL-soft(可选功能)
|
---Dependencer project
  |
  ---GLFW(version 3.0)
  ---IMGUI(version 1.90.8)
```
## 问题
1. vulkan按照教程使用mailbox呈现方式的时候，当点击窗口、拖动窗口、放大缩小窗口时验证层会报错VID-00067,实在不清楚怎么解决，但是不会导致程序崩溃，没啥影响。(已经修复！)