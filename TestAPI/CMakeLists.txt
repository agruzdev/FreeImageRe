
file(GLOB all_test_sources ./*.cpp ./*.h)

include(GoogleTest)

add_executable(TestAPI ${all_test_sources})

target_include_directories(TestAPI PRIVATE
	${FREEIMAGE_INCLUDE_DIR}
	${CMAKE_SOURCE_DIR}/3rdParty/Yato/include
)
target_link_libraries(TestAPI PRIVATE FreeImage LibGTestMain)

set(TESTAPI_WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/TestAPI)
set(TESTAPI_RUNTIME_PATH ${EXTERNALPROJECT_BINARY_ROOT}/heif/install/bin)
set(TESTAPI_RUNTIME_LIBRARY_PATH ${EXTERNALPROJECT_BINARY_ROOT}/heif/install/lib)

# libheif is opened at runtime with dlopen()/LoadLibrary(), it is not linked into the test executable.
# Windows finds the DLL in PATH, other systems need LD_LIBRARY_PATH (DYLD_LIBRARY_PATH on macOS).
if (WIN32)
	set(TESTAPI_ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${TESTAPI_RUNTIME_PATH}")
elseif (APPLE)
	set(TESTAPI_ENVIRONMENT_MODIFICATION "DYLD_LIBRARY_PATH=path_list_prepend:${TESTAPI_RUNTIME_LIBRARY_PATH}")
else()
	set(TESTAPI_ENVIRONMENT_MODIFICATION "LD_LIBRARY_PATH=path_list_prepend:${TESTAPI_RUNTIME_LIBRARY_PATH}")
endif()

set_target_properties(TestAPI PROPERTIES
	VS_DEBUGGER_WORKING_DIRECTORY ${TESTAPI_WORKING_DIRECTORY}
	VS_DEBUGGER_ENVIRONMENT "PATH=%PATH%;${TESTAPI_RUNTIME_PATH}"
)

if(BUILD_TESTING)
	gtest_discover_tests(TestAPI
		DISCOVERY_MODE PRE_TEST
		WORKING_DIRECTORY ${TESTAPI_WORKING_DIRECTORY}
		PROPERTIES
			ENVIRONMENT_MODIFICATION "${TESTAPI_ENVIRONMENT_MODIFICATION}"
	)
endif()
