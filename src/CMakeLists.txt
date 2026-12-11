        
cmake_minimum_required(VERSION 3.20)
project(autoX32)

enable_testing()

set (CMAKE_CXX_STANDARD 20)

find_package(PkgConfig)
pkg_check_modules(GTKMM gtkmm-3.0)
pkg_check_modules(LO liblo)
pkg_check_modules(JACK jack)
pkg_search_module(GLIB glib-2.0)
pkg_search_module(X11 REQUIRED x11)
pkg_search_module(CONFIG REQUIRED libconfig)

find_package(LibXml2 REQUIRED)

include_directories(${GTKMM_INCLUDE_DIRS} ${LO_INCLUDE_DIRS} . ui backend utils res dlg embedded)
link_directories(${GTKMM_LIBRARY_DIRS} ${LO_LIBRARY_DIRS})

add_executable(autoX32 
        autoX32.cpp 
        autoX32_service.cpp 
        OService.cpp OTrackStore.cpp 
        OEngine.cpp 
        OProject.cpp
        
        backend/OButton.cpp
        backend/OTouchButton.cpp
        backend/OTimedButton.cpp
        backend/OWheel.cpp
        backend/OMidiMtc.cpp
        backend/ODAW.cpp
        backend/OX32.cpp
        backend/OController.cpp
        backend/OJack.cpp
        backend/OJackInput.cpp
        backend/OJackOutput.cpp
        backend/OscMessage.cpp
        backend/OscCache.cpp
        backend/OscValue.cpp

        ui/autoX32_UI.cpp 
        ui/OMainWnd.cpp 
        ui/OMainWndUI.cpp 
        ui/OMainWndEvents.cpp 
        ui/OMainWndProcess.cpp 
        ui/OMainWndProcessBackend.cpp 
        ui/OThinWnd.cpp 
        ui/OTracksLayout.cpp 
        ui/OTimeView.cpp 
        ui/OTimeDraw.cpp 
        ui/OTrackDrawBase.cpp 
        ui/OTrackDraw.cpp 
        ui/OTrackDrawThin.cpp 
        ui/OTrackView.cpp 
        ui/OPlayHead.cpp 
        ui/OOverView.cpp 
        ui/OCustomWidget.cpp 
        ui/OTrackSizer.cpp 

        embedded/main.cpp
        embedded/trackdlg.cpp
        embedded/connectDlg.cpp
        embedded/trackview.cpp
        embedded/timeview.cpp

        res/autoX32_css.cpp 

        dlg/OTrackDlg.cpp
        dlg/ODlgRanges.cpp
        dlg/OConnectDlg.cpp
        dlg/ODlgPrefs.cpp
        dlg/ODlgLayout.cpp

        utils/OConfig.cpp
        utils/OTimer.cpp
        utils/OQueue.cpp)

target_link_libraries(autoX32 PUBLIC LibXml2::LibXml2 
        ${LO_LINK_LIBRARIES} 
        ${JACK_LINK_LIBRARIES} 
        ${GLIB_LINK_LIBRARIES} 
        ${GTKMM_LINK_LIBRARIES} 
        ${X11_LINK_LIBRARIES}
        ${CONFIG_LINK_LIBRARIES}
        )

add_executable(test_mixer_cache
        tests/test_mixer_cache.cpp
        backend/OscCache.cpp
        backend/OscMessage.cpp
        backend/OscValue.cpp)

target_link_libraries(test_mixer_cache PRIVATE LibXml2::LibXml2 ${LO_LINK_LIBRARIES})
add_test(NAME mixer_cache_startup COMMAND test_mixer_cache)

add_executable(test_project_ranges
        tests/test_project_ranges.cpp
        OProject.cpp
        OTrackStore.cpp
        backend/OscCache.cpp
        backend/OscMessage.cpp
        backend/OscValue.cpp)

target_link_libraries(test_project_ranges PRIVATE LibXml2::LibXml2 ${LO_LINK_LIBRARIES})
add_test(NAME project_ranges COMMAND test_project_ranges)
