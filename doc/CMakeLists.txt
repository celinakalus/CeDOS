find_package(Doxygen)
include(FetchContent)

if (DOXYGEN_FOUND)
	set(CEDOS_ROOT $ENV{CEDOS_ROOT})

	FetchContent_Declare(
		doxygen-awesome-css
		URL https://github.com/jothepro/doxygen-awesome-css/archive/refs/tags/v2.4.1.zip
	)
	FetchContent_MakeAvailable(doxygen-awesome-css)

	set(DOXYGEN_IN ${CMAKE_CURRENT_SOURCE_DIR}/doxygen.in)
	set(DOXYGEN_OUT ${CMAKE_CURRENT_BINARY_DIR}/doxygen.cfg)

	FetchContent_GetProperties(doxygen-awesome-css SOURCE_DIR AWESOME_CSS_DIR)

	set(LAYOUT_FILE ${CMAKE_CURRENT_SOURCE_DIR}/layout.xml)

	configure_file(${DOXYGEN_IN} ${DOXYGEN_OUT})

	add_custom_target(cedos-doc ALL
		COMMAND ${DOXYGEN_EXECUTABLE} ${DOXYGEN_OUT}
		WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
		VERBATIM)
endif()
