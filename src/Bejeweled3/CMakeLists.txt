project(Bejeweled3)

if(WIN32)
    add_executable(${PROJECT_NAME} WIN32 "")
else()
    add_executable(${PROJECT_NAME} "")
endif()

target_sources(${PROJECT_NAME} PRIVATE
    Bej3.cpp
    Bej3App.cpp
    Bej3App.h
    Resources.cpp
    Resources.h
    Background.cpp
    Background.h
    FacebookWidget.cpp
    FacebookWidget.h
    MainMenu.cpp
    MainMenu.h
    Board.cpp
    Board.h
    BlitzBoard.cpp
    BlitzBoard.h
    Menu.cpp
    Menu.h
    BoostWidget.cpp
    BoostWidget.h
    Tooltip.cpp
    Tooltip.h
    Bej3Dialog.cpp
    Bej3Dialog.h
    HighScores.cpp
    HighScores.h
    Profile.cpp
    Profile.h
    Bej3Button.cpp
    Bej3Button.h
    Bej3ButtonListener.cpp
    Bej3ButtonListener.h
    OptionsDialog.cpp
    OptionsDialog.h
    RecordsScreen.cpp
    RecordsScreen.h
    CrystalBall.cpp
    CrystalBall.h
    HelpDialog.cpp
    HelpDialog.h
    WelcomeDialog.cpp
    WelcomeDialog.h
    FBWelcomeDialog.cpp
    FBWelcomeDialog.h
    NewUserDialog.cpp
    NewUserDialog.h
    UserSelectionDialog.cpp
    UserSelectionDialog.h
    WebBrowserWidget.cpp
    WebBrowserWidget.h
    ReplayRenderer.cpp
    ReplayRenderer.h
    GraphicsRecorder.cpp
    GraphicsRecorder.h
    UnderDialogWidget.cpp
    UnderDialogWidget.h
    CustomBassMusicInterface.cpp
    CustomBassMusicInterface.h
    WorkerThread.cpp
    WorkerThread.h
    Utils.cpp
    Utils.h
    PopDRMComm.cpp
    PopDRMComm.h
)

target_link_libraries(${PROJECT_NAME} Sexy::AppFramework Sexy::BrowserLib)
