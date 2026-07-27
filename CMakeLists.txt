cmake_minimum_required(VERSION 3.24)

project(DynamicVelvetDecorrelator
	VERSION 1.0.0
	DESCRIPTION "A dynamic velvet-noise audio decorrelator"
	LANGUAGES CXX)

option(VND_BUILD_VST3 "Build the VST3 plug-in" ON)
option(VND_BUILD_TESTS "Build the DSP tests" ON)

add_library(velvet-core STATIC
	src/processor.cpp
	include/velvet/processor.h)
target_include_directories(velvet-core PUBLIC include)
target_compile_features(velvet-core PUBLIC cxx_std_17)
set_target_properties(velvet-core PROPERTIES
	POSITION_INDEPENDENT_CODE ON)

if(VND_BUILD_TESTS)
	enable_testing()
	add_executable(velvet-processor-tests tests/processor_tests.cpp)
	target_link_libraries(velvet-processor-tests PRIVATE velvet-core)
	add_test(NAME velvet-processor-tests COMMAND velvet-processor-tests)
endif()

if(VND_BUILD_VST3)
	include(FetchContent)
	# The SDK's plug-in helper wires moduleinfotool and validator into every
	# target, so keep the utility targets enabled when validation is enabled.
	set(SMTG_ADD_VST3_UTILITIES ON CACHE BOOL "" FORCE)
	set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
	set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
	set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
	set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
	set(SMTG_RUN_VST_VALIDATOR ON CACHE BOOL "" FORCE)
	set(SMTG_CXX_STANDARD 17 CACHE STRING "" FORCE)
	FetchContent_Declare(vst3sdk
		GIT_REPOSITORY https://github.com/steinbergmedia/vst3sdk.git
		GIT_TAG v3.8.0_build_66
		GIT_SHALLOW TRUE
		GIT_SUBMODULES_RECURSE TRUE)
	FetchContent_MakeAvailable(vst3sdk)
	smtg_enable_vst3_sdk()

	smtg_add_vst3plugin(DynamicVelvetDecorrelator
		src/plugin_controller.cpp
		src/plugin_controller.h
		src/plugin_entry.cpp
		src/plugin_ids.h
		src/plugin_processor.cpp
		src/plugin_processor.h)
	target_link_libraries(DynamicVelvetDecorrelator
		PRIVATE sdk velvet-core)
	target_compile_features(DynamicVelvetDecorrelator PRIVATE cxx_std_17)
	smtg_target_configure_version_file(DynamicVelvetDecorrelator)

	if(SMTG_MAC)
		smtg_target_set_bundle(DynamicVelvetDecorrelator
			BUNDLE_IDENTIFIER com.github.115dkk.dynamic-velvet-decorrelator
			COMPANY_NAME "115dkk")
	endif()
endif()
