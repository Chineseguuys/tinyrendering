-- 配置 spdlog 依赖（优先使用系统安装版本）
--add_requires("spdlog", {system = true})
--add_requires("fmt", {system=true, alias = "fmt"})

add_rules("mode.debug", "mode.release")

-- compile toolchain
set_toolchains("gcc")
set_languages("c99", "c++17")
-- disable rtti
add_cxxflags("-fno-rtti", {tools = "gcc"})
-- for backtrace
add_cxxflags("-rdynamic",  {tools = "gcc"})

if is_mode("debug") then
    set_symbols("debug")
    set_optimize("none")
    set_strip("none")
end

target("tagimage")
    set_kind("static")
    add_files("./ext/tgaimage.cpp")
    add_includedirs("./ext/")

target("model")
    set_kind("static")
    add_files("./ext/model.cpp")
    add_includedirs("./ext/")

-- 定义目标类型为可执行程序
target("main")
    set_kind("binary")

    -- 添加源文件
    add_files("./lesson3/render_african_head_uvs.cpp")

    add_includedirs("./ext/")
    add_deps("tagimage", "model")
    add_links("tagimage", "model");

    -- 生成 compile_commands.json（需要先安装插件）
    add_rules("plugin.compile_commands.autoupdate")

    -- xmake run 的执行环境目录，默认是二进制文件的目录
    set_rundir("$(projectdir)/")
