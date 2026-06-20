cmake_minimum_required (VERSION 3.8)

project ("OpenPanel-Cpp")

add_library(OpenPanelCpp
	"./sources/model.cpp"
	"./sources/analytics.cpp"
	"./sources/provider/provider.cpp"
	"./sources/provider/manual_provider.cpp"
	"./sources/provider/auto_provider.cpp"
	"./sources/provider/worker_provider.cpp"
	"./sources/net/client.cpp"
)

if(CMAKE_OPENPANEL_USE_HTTPLIB)
	target_sources(OpenPanelCpp PRIVATE "./sources/net/httplib.cpp")

	target_link_libraries(OpenPanelCpp PUBLIC httplib)
	target_compile_definitions(OpenPanelCpp PUBLIC OPENPANEL_USE_HTTPLIB=1)
endif()

if(CMAKE_OPENPANEL_USE_BOOST)
	target_sources(OpenPanelCpp PRIVATE "./sources/net/boost.cpp")

	find_package(Boost REQUIRED)
	find_package(OpenSSL REQUIRED)

	target_link_directories(OpenPanelCpp PUBLIC ${Boost_LIBRARY_DIR_RELEASE})
	target_include_directories(OpenPanelCpp PUBLIC ${OPENSSL_INCLUDE_DIR} PUBLIC ${Boost_INCLUDE_DIR})
	target_link_libraries(OpenPanelCpp PUBLIC ${OPENSSL_LIBRARIES} PUBLIC ${Boost_LIBRARIES})

	target_compile_definitions(OpenPanelCpp PUBLIC OPENPANEL_USE_BOOST=1)
endif()

find_package(Threads REQUIRED)
target_link_libraries(OpenPanelCpp PUBLIC Threads::Threads)

target_include_directories(OpenPanelCpp
	PUBLIC "./include"
)
target_precompile_headers(OpenPanelCpp
	PUBLIC "./include/openpanel/model.hpp"
	PUBLIC "./include/openpanel/analytics.hpp"
)
target_compile_features(OpenPanelCpp PRIVATE cxx_std_17)
