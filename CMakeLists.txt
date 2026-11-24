CMAKE_MINIMUM_REQUIRED(VERSION 3.15..4.3.2)
SET(CMAKE_TOOLCHAIN_FILE "toolchain.cmake")
PROJECT(lethe VERSION 0.1 DESCRIPTION "Operating system targeting x86_64 platforms" LANGUAGES C)
SET(CMAKE_INSTALL_PREFIX "")
UNSET(CMAKE_INSTALL_PREFIX)
SET(CMAKE_EXPORT_COMPILE_COMMANDS ON)
EXECUTE_PROCESS(COMMAND ${PROJECT_SOURCE_DIR}/misc/lethe-configurator ${PROJECT_SOURCE_DIR}/Config ${PROJECT_BINARY_DIR}/config.cmake WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
INCLUDE(${PROJECT_BINARY_DIR}/config.cmake)
SET(LETHE_INITRAMFS_SOURCE ${PROJECT_SOURCE_DIR}/initramfs)
IF (DEFINED FEATURE_USE_STB)
	ADD_COMPILE_DEFINITIONS(UTILS_STB)
ENDIF ()	
ADD_COMPILE_OPTIONS(-ffreestanding
        -nostdlib
        -fshort-wchar
        -mno-red-zone
        -fno-stack-protector
        -mno-mmx
        -mno-sse
        -mno-sse2
        -fno-PIC
        -fno-PIE
        -mcmodel=large
	$<$<CONFIG:DEBUG>:-g>
        $<$<NOT:$<CONFIG:DEBUG>>:-O2>)

ADD_LINK_OPTIONS(
        -nostdlib
        --static
        -Wl,-z,max-page-size=0x1000
        $<$<NOT:$<CONFIG:DEBUG>>:-O2>)
ADD_COMPILE_DEFINITIONS(__is_libk)
INCLUDE_DIRECTORIES(kernel/include)
INCLUDE_DIRECTORIES(libc/include)
ADD_SUBDIRECTORY(libc)
ADD_COMPILE_OPTIONS(-mcmodel=large)
file(CREATE_LINK
  "${CMAKE_BINARY_DIR}/compile_commands.json"
  "${CMAKE_SOURCE_DIR}/compile_commands.json"
  SYMBOLIC
)
#ADD_SUBDIRECTORY(modules/aml)
ADD_SUBDIRECTORY(utils)
INCLUDE_DIRECTORIES(utils/include)
#INCLUDE_DIRECTORIES(lethe-aml/aml/include)
ADD_SUBDIRECTORY(kernel)
ADD_SUBDIRECTORY(bootloaders)
ADD_SUBDIRECTORY(templates)
