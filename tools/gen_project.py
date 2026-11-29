#!/usr/bin/env python3
"""Writes ToyStory2Splitscreen.vcxproj and its .filters from the files under src/.

Run from anywhere after adding, removing or moving a source file:
    python tools/gen_project.py
"""

from pathlib import Path
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parent.parent
NAME = "ToyStory2Splitscreen"
GUID = "{8E49E2A7-4D62-4C19-9A88-7F2B44110001}"
GAME_DIR = "TS2_GAME_DIR"

POST_BUILD = (
    'copy /Y "$(ProjectDir)lib\\SDL3\\lib\\x86\\SDL3.dll" "$(OutDir)" >nul\n'
    'if exist "$(ProjectDir)assets\\" xcopy /E /I /Y /Q "$(ProjectDir)assets" "$(OutDir)assets\\" >nul\n'
    f'if defined {GAME_DIR} copy /Y "$(TargetPath)" "%{GAME_DIR}%\\" && '
    f'copy /Y "$(OutDir)SDL3.dll" "%{GAME_DIR}%\\"\n'
    f'if defined {GAME_DIR} if exist "$(OutDir)assets\\" '
    f'xcopy /E /I /Y /Q "$(OutDir)assets" "%{GAME_DIR}%\\assets\\" >nul'
)
POST_MESSAGE = (
    f"Copying SDL3.dll and assets next to the mod (and all of them to %{GAME_DIR}% when it is set)"
)

COMMON_DEFINES = "WIN32;_WINDOWS;WIN32_LEAN_AND_MEAN;NOMINMAX;_CRT_SECURE_NO_WARNINGS"
INCLUDES = "$(ProjectDir)src;$(ProjectDir)lib\\SDL3\\include;$(ProjectDir)lib\\Detours\\include"


def sources(pattern):
    return sorted(str(p.relative_to(ROOT)).replace("/", "\\") for p in (ROOT / "src").rglob(pattern))


def configuration(name, debug):
    condition = f"'$(Configuration)|$(Platform)'=='{name}|Win32'"
    compile_extra = "" if debug else (
        "      <Optimization>MaxSpeed</Optimization>\n"
        "      <FunctionLevelLinking>true</FunctionLevelLinking>\n"
        "      <IntrinsicFunctions>true</IntrinsicFunctions>\n"
    )
    link_extra = "" if debug else (
        "      <EnableCOMDATFolding>true</EnableCOMDATFolding>\n"
        "      <OptimizeReferences>true</OptimizeReferences>\n"
    )
    return f"""  <ItemDefinitionGroup Condition="{condition}">
    <ClCompile>
      <WarningLevel>Level4</WarningLevel>
      <SDLCheck>false</SDLCheck>
      <ConformanceMode>true</ConformanceMode>
      <LanguageStandard>stdcpp20</LanguageStandard>
      <MultiProcessorCompilation>true</MultiProcessorCompilation>
      <AdditionalOptions>/utf-8 %(AdditionalOptions)</AdditionalOptions>
      <PreprocessorDefinitions>{COMMON_DEFINES};{'_DEBUG' if debug else 'NDEBUG'};%(PreprocessorDefinitions)</PreprocessorDefinitions>
      <AdditionalIncludeDirectories>{INCLUDES};%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
      <RuntimeLibrary>{'MultiThreadedDebug' if debug else 'MultiThreaded'}</RuntimeLibrary>
{compile_extra}    </ClCompile>
    <Link>
      <SubSystem>Windows</SubSystem>
      <GenerateDebugInformation>{'true' if debug else 'false'}</GenerateDebugInformation>
      <AdditionalDependencies>detours.lib;psapi.lib;%(AdditionalDependencies)</AdditionalDependencies>
      <AdditionalLibraryDirectories>$(ProjectDir)lib\\Detours\\lib.X86;%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories>
{link_extra}    </Link>
    <ResourceCompile>
      <PreprocessorDefinitions>{'_DEBUG' if debug else 'NDEBUG'};%(PreprocessorDefinitions)</PreprocessorDefinitions>
      <AdditionalIncludeDirectories>$(ProjectDir)src;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
    </ResourceCompile>
    <PostBuildEvent>
      <Command>{escape(POST_BUILD)}</Command>
      <Message>{escape(POST_MESSAGE)}</Message>
    </PostBuildEvent>
  </ItemDefinitionGroup>
"""


def property_groups():
    out = ""
    for name, debug in (("Debug", True), ("Release", False)):
        condition = f"'$(Configuration)|$(Platform)'=='{name}|Win32'"
        out += f"""  <PropertyGroup Condition="{condition}" Label="Configuration">
    <ConfigurationType>DynamicLibrary</ConfigurationType>
    <UseDebugLibraries>{'true' if debug else 'false'}</UseDebugLibraries>
    <PlatformToolset>v143</PlatformToolset>
    <CharacterSet>MultiByte</CharacterSet>
{'' if debug else '    <WholeProgramOptimization>true</WholeProgramOptimization>' + chr(10)}  </PropertyGroup>
"""
    return out


def output_groups():
    out = ""
    for name in ("Debug", "Release"):
        condition = f"'$(Configuration)|$(Platform)'=='{name}|Win32'"
        out += f"""  <PropertyGroup Condition="{condition}">
    <OutDir>$(SolutionDir)bin\\$(Configuration)\\</OutDir>
    <IntDir>$(SolutionDir)obj\\$(ProjectName)\\$(Configuration)\\</IntDir>
    <TargetName>{NAME}</TargetName>
    <TargetExt>.asi</TargetExt>
  </PropertyGroup>
"""
    return out


def project(cpp, hpp, rc):
    items = lambda tag, files: "".join(f'    <{tag} Include="{f}" />\n' for f in files)
    return f"""<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations">
    <ProjectConfiguration Include="Debug|Win32">
      <Configuration>Debug</Configuration>
      <Platform>Win32</Platform>
    </ProjectConfiguration>
    <ProjectConfiguration Include="Release|Win32">
      <Configuration>Release</Configuration>
      <Platform>Win32</Platform>
    </ProjectConfiguration>
  </ItemGroup>
  <PropertyGroup Label="Globals">
    <VCProjectVersion>17.0</VCProjectVersion>
    <Keyword>Win32Proj</Keyword>
    <ProjectGuid>{GUID}</ProjectGuid>
    <RootNamespace>{NAME}</RootNamespace>
    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />
{property_groups()}  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />
  <ImportGroup Label="PropertySheets">
    <Import Project="$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props" Condition="exists('$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props')" Label="LocalAppDataPlatform" />
  </ImportGroup>
{output_groups()}{configuration('Debug', True)}{configuration('Release', False)}  <ItemGroup>
{items('ClCompile', cpp)}  </ItemGroup>
  <ItemGroup>
{items('ClInclude', hpp)}  </ItemGroup>
  <ItemGroup>
{items('ResourceCompile', rc)}  </ItemGroup>
  <ItemGroup>
    <None Include="config\\{NAME}.ini" />
  </ItemGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />
</Project>
"""


def filters(cpp, hpp, rc):
    folders = sorted({f.rsplit("\\", 1)[0] for f in cpp + hpp + rc} | {"src"})
    groups = "".join(f'    <Filter Include="{d}" />\n' for d in folders)
    items = lambda tag, files: "".join(
        f'    <{tag} Include="{f}">\n      <Filter>{f.rsplit(chr(92), 1)[0]}</Filter>\n    </{tag}>\n' for f in files
    )
    return f"""<?xml version="1.0" encoding="utf-8"?>
<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup>
{groups}  </ItemGroup>
  <ItemGroup>
{items('ClCompile', cpp)}  </ItemGroup>
  <ItemGroup>
{items('ClInclude', hpp)}  </ItemGroup>
  <ItemGroup>
{items('ResourceCompile', rc)}  </ItemGroup>
  <ItemGroup>
    <None Include="config\\{NAME}.ini" />
  </ItemGroup>
</Project>
"""


def write(path, text):
    path.write_bytes(text.replace("\n", "\r\n").encode("utf-8-sig"))


def main():
    cpp, hpp, rc = sources("*.cpp"), sources("*.hpp"), sources("*.rc")
    write(ROOT / f"{NAME}.vcxproj", project(cpp, hpp, rc))
    write(ROOT / f"{NAME}.vcxproj.filters", filters(cpp, hpp, rc))
    print(f"{len(cpp)} sources, {len(hpp)} headers, {len(rc)} resources")


if __name__ == "__main__":
    main()
