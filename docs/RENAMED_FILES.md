# Renamed files

The folders of the original source were moved:

| Original | ja2-cealed |
|---|---|
| `ja2/Build/` | `src/` |
| `Standard Gaming Platform/` | `src/SGP/` |

File names were made consistent: `_` instead of spaces, words start with a capital letter, abbreviations are
written in capitals (`AIM.c`, `FOV.c`) and endings in small letters. Includes and comments use the new names.
Files that are not listed here kept their name.

| Original | ja2-cealed |
|---|---|
| `SFI Source Code license agreement.txt` | `SFI_Source_Code_license_agreement.txt` |
| `Standard Gaming Platform/Button Sound Control.c` | `src/SGP/Button_Sound_Control.c` |
| `Standard Gaming Platform/Button Sound Control.h` | `src/SGP/Button_Sound_Control.h` |
| `Standard Gaming Platform/Button System.c` | `src/SGP/Button_System.c` |
| `Standard Gaming Platform/Button System.h` | `src/SGP/Button_System.h` |
| `Standard Gaming Platform/Cursor Control.c` | `src/SGP/Cursor_Control.c` |
| `Standard Gaming Platform/Cursor Control.h` | `src/SGP/Cursor_Control.h` |
| `Standard Gaming Platform/DEBUG.C` | `src/SGP/Debug.c` |
| `Standard Gaming Platform/DEBUG.H` | `src/SGP/Debug.h` |
| `Standard Gaming Platform/DirectDraw Calls.c` | `src/SGP/DirectDraw_Calls.c` |
| `Standard Gaming Platform/DirectDraw Calls.h` | `src/SGP/DirectDraw_Calls.h` |
| `Standard Gaming Platform/JA2 SGP ALL.H` | `src/SGP/JA2_SGP_All.h` |
| `Standard Gaming Platform/Ja2 Libs.c` | `src/SGP/Ja2_Libs.c` |
| `Standard Gaming Platform/Ja2 Libs.h` | `src/SGP/Ja2_Libs.h` |
| `Standard Gaming Platform/PCX.C` | `src/SGP/PCX.c` |
| `Standard Gaming Platform/english.h` | `src/SGP/English.h` |
| `Standard Gaming Platform/himage.c` | `src/SGP/HImage.c` |
| `Standard Gaming Platform/himage.h` | `src/SGP/HImage.h` |
| `Standard Gaming Platform/imgfmt.h` | `src/SGP/ImgFmt.h` |
| `Standard Gaming Platform/impTGA.c` | `src/SGP/ImpTGA.c` |
| `Standard Gaming Platform/impTGA.h` | `src/SGP/ImpTGA.h` |
| `Standard Gaming Platform/input.c` | `src/SGP/Input.c` |
| `Standard Gaming Platform/input.h` | `src/SGP/Input.h` |
| `Standard Gaming Platform/line.c` | `src/SGP/Line.c` |
| `Standard Gaming Platform/line.h` | `src/SGP/Line.h` |
| `Standard Gaming Platform/mousesystem.c` | `src/SGP/MouseSystem.c` |
| `Standard Gaming Platform/mousesystem.h` | `src/SGP/MouseSystem.h` |
| `Standard Gaming Platform/mousesystem_macros.h` | `src/SGP/MouseSystem_Macros.h` |
| `Standard Gaming Platform/pcx.h` | `src/SGP/PCX.h` |
| `Standard Gaming Platform/random.h` | `src/SGP/Random.h` |
| `Standard Gaming Platform/sgp.c` | `src/SGP/SGP.c` |
| `Standard Gaming Platform/sgp.h` | `src/SGP/SGP.h` |
| `Standard Gaming Platform/shading.c` | `src/SGP/Shading.c` |
| `Standard Gaming Platform/shading.h` | `src/SGP/Shading.h` |
| `Standard Gaming Platform/soundman.c` | `src/SGP/SoundMan.c` |
| `Standard Gaming Platform/soundman.h` | `src/SGP/SoundMan.h` |
| `Standard Gaming Platform/timer.c` | `src/SGP/Timer.c` |
| `Standard Gaming Platform/timer.h` | `src/SGP/Timer.h` |
| `Standard Gaming Platform/trle.h` | `src/SGP/TRLE.h` |
| `Standard Gaming Platform/video.c` | `src/SGP/Video.c` |
| `Standard Gaming Platform/video.h` | `src/SGP/Video.h` |
| `Standard Gaming Platform/vobject.c` | `src/SGP/VObject.c` |
| `Standard Gaming Platform/vobject.h` | `src/SGP/VObject.h` |
| `Standard Gaming Platform/vobject_blitters.c` | `src/SGP/VObject_Blitters.c` |
| `Standard Gaming Platform/vobject_blitters.h` | `src/SGP/VObject_Blitters.h` |
| `Standard Gaming Platform/vobject_private.h` | `src/SGP/VObject_Private.h` |
| `Standard Gaming Platform/vsurface.c` | `src/SGP/VSurface.c` |
| `Standard Gaming Platform/vsurface.h` | `src/SGP/VSurface.h` |
| `Standard Gaming Platform/vsurface_private.h` | `src/SGP/VSurface_Private.h` |
| `ja2/Build/Editor/Button Defines.h` | `src/Editor/Button_Defines.h` |
| `ja2/Build/Editor/Cursor Modes.c` | `src/Editor/Cursor_Modes.c` |
| `ja2/Build/Editor/Cursor Modes.h` | `src/Editor/Cursor_Modes.h` |
| `ja2/Build/Editor/Editor All.h` | `src/Editor/Editor_All.h` |
| `ja2/Build/Editor/Editor Callback Prototypes.h` | `src/Editor/Editor_Callback_Prototypes.h` |
| `ja2/Build/Editor/Editor Callbacks.c` | `src/Editor/Editor_Callbacks.c` |
| `ja2/Build/Editor/Editor Modes.c` | `src/Editor/Editor_Modes.c` |
| `ja2/Build/Editor/Editor Modes.h` | `src/Editor/Editor_Modes.h` |
| `ja2/Build/Editor/Editor Taskbar Creation.c` | `src/Editor/Editor_Taskbar_Creation.c` |
| `ja2/Build/Editor/Editor Taskbar Creation.h` | `src/Editor/Editor_Taskbar_Creation.h` |
| `ja2/Build/Editor/Editor Taskbar Utils.c` | `src/Editor/Editor_Taskbar_Utils.c` |
| `ja2/Build/Editor/Editor Taskbar Utils.h` | `src/Editor/Editor_Taskbar_Utils.h` |
| `ja2/Build/Editor/Editor Undo.c` | `src/Editor/Editor_Undo.c` |
| `ja2/Build/Editor/Editor Undo.h` | `src/Editor/Editor_Undo.h` |
| `ja2/Build/Editor/Item Statistics.c` | `src/Editor/Item_Statistics.c` |
| `ja2/Build/Editor/Item Statistics.h` | `src/Editor/Item_Statistics.h` |
| `ja2/Build/Editor/Road Smoothing.c` | `src/Editor/Road_Smoothing.c` |
| `ja2/Build/Editor/Road Smoothing.h` | `src/Editor/Road_Smoothing.h` |
| `ja2/Build/Editor/Sector Summary.c` | `src/Editor/Sector_Summary.c` |
| `ja2/Build/Editor/Sector Summary.h` | `src/Editor/Sector_Summary.h` |
| `ja2/Build/Editor/Smoothing Utils.c` | `src/Editor/Smoothing_Utils.c` |
| `ja2/Build/Editor/Smoothing Utils.h` | `src/Editor/Smoothing_Utils.h` |
| `ja2/Build/Editor/Summary Info.h` | `src/Editor/Summary_Info.h` |
| `ja2/Build/Editor/edit_sys.c` | `src/Editor/Edit_Sys.c` |
| `ja2/Build/Editor/edit_sys.h` | `src/Editor/Edit_Sys.h` |
| `ja2/Build/Editor/editscreen.c` | `src/Editor/EditScreen.c` |
| `ja2/Build/Editor/editscreen.h` | `src/Editor/EditScreen.h` |
| `ja2/Build/Editor/messagebox.c` | `src/Editor/MessageBox.c` |
| `ja2/Build/Editor/messagebox.h` | `src/Editor/MessageBox.h` |
| `ja2/Build/Editor/newsmooth.c` | `src/Editor/NewSmooth.c` |
| `ja2/Build/Editor/newsmooth.h` | `src/Editor/NewSmooth.h` |
| `ja2/Build/Editor/popupmenu.c` | `src/Editor/PopupMenu.c` |
| `ja2/Build/Editor/popupmenu.h` | `src/Editor/PopupMenu.h` |
| `ja2/Build/Editor/selectwin.c` | `src/Editor/SelectWin.c` |
| `ja2/Build/Editor/selectwin.h` | `src/Editor/SelectWin.h` |
| `ja2/Build/Editor/smooth.c` | `src/Editor/Smooth.c` |
| `ja2/Build/Editor/smooth.h` | `src/Editor/Smooth.h` |
| `ja2/Build/Fade Screen.c` | `src/Fade_Screen.c` |
| `ja2/Build/Fade Screen.h` | `src/Fade_Screen.h` |
| `ja2/Build/JA2 All.h` | `src/JA2_All.h` |
| `ja2/Build/JA2 Demo Ads.h` | `src/JA2_Demo_Ads.h` |
| `ja2/Build/JA2 Splash.c` | `src/JA2_Splash.c` |
| `ja2/Build/JA2 Splash.h` | `src/JA2_Splash.h` |
| `ja2/Build/Language Defines.h` | `src/Language_Defines.h` |
| `ja2/Build/Laptop/AimArchives.c` | `src/Laptop/AIMArchives.c` |
| `ja2/Build/Laptop/AimArchives.h` | `src/Laptop/AIMArchives.h` |
| `ja2/Build/Laptop/AimFacialIndex.c` | `src/Laptop/AIMFacialIndex.c` |
| `ja2/Build/Laptop/AimFacialIndex.h` | `src/Laptop/AIMFacialIndex.h` |
| `ja2/Build/Laptop/AimHistory.c` | `src/Laptop/AIMHistory.c` |
| `ja2/Build/Laptop/AimHistory.h` | `src/Laptop/AIMHistory.h` |
| `ja2/Build/Laptop/AimLinks.c` | `src/Laptop/AIMLinks.c` |
| `ja2/Build/Laptop/AimLinks.h` | `src/Laptop/AIMLinks.h` |
| `ja2/Build/Laptop/AimMembers.c` | `src/Laptop/AIMMembers.c` |
| `ja2/Build/Laptop/AimMembers.h` | `src/Laptop/AIMMembers.h` |
| `ja2/Build/Laptop/AimPolicies.c` | `src/Laptop/AIMPolicies.c` |
| `ja2/Build/Laptop/AimPolicies.h` | `src/Laptop/AIMPolicies.h` |
| `ja2/Build/Laptop/AimSort.c` | `src/Laptop/AIMSort.c` |
| `ja2/Build/Laptop/AimSort.h` | `src/Laptop/AIMSort.h` |
| `ja2/Build/Laptop/IMP AboutUs.c` | `src/Laptop/IMP_AboutUs.c` |
| `ja2/Build/Laptop/IMP AboutUs.h` | `src/Laptop/IMP_AboutUs.h` |
| `ja2/Build/Laptop/IMP Attribute Entrance.c` | `src/Laptop/IMP_Attribute_Entrance.c` |
| `ja2/Build/Laptop/IMP Attribute Entrance.h` | `src/Laptop/IMP_Attribute_Entrance.h` |
| `ja2/Build/Laptop/IMP Attribute Finish.c` | `src/Laptop/IMP_Attribute_Finish.c` |
| `ja2/Build/Laptop/IMP Attribute Finish.h` | `src/Laptop/IMP_Attribute_Finish.h` |
| `ja2/Build/Laptop/IMP Attribute Selection.c` | `src/Laptop/IMP_Attribute_Selection.c` |
| `ja2/Build/Laptop/IMP Attribute Selection.h` | `src/Laptop/IMP_Attribute_Selection.h` |
| `ja2/Build/Laptop/IMP Begin Screen.c` | `src/Laptop/IMP_Begin_Screen.c` |
| `ja2/Build/Laptop/IMP Begin Screen.h` | `src/Laptop/IMP_Begin_Screen.h` |
| `ja2/Build/Laptop/IMP Compile Character.c` | `src/Laptop/IMP_Compile_Character.c` |
| `ja2/Build/Laptop/IMP Compile Character.h` | `src/Laptop/IMP_Compile_Character.h` |
| `ja2/Build/Laptop/IMP Confirm.c` | `src/Laptop/IMP_Confirm.c` |
| `ja2/Build/Laptop/IMP Confirm.h` | `src/Laptop/IMP_Confirm.h` |
| `ja2/Build/Laptop/IMP Finish.c` | `src/Laptop/IMP_Finish.c` |
| `ja2/Build/Laptop/IMP Finish.h` | `src/Laptop/IMP_Finish.h` |
| `ja2/Build/Laptop/IMP HomePage.c` | `src/Laptop/IMP_HomePage.c` |
| `ja2/Build/Laptop/IMP HomePage.h` | `src/Laptop/IMP_HomePage.h` |
| `ja2/Build/Laptop/IMP MainPage.c` | `src/Laptop/IMP_MainPage.c` |
| `ja2/Build/Laptop/IMP MainPage.h` | `src/Laptop/IMP_MainPage.h` |
| `ja2/Build/Laptop/IMP Personality Entrance.c` | `src/Laptop/IMP_Personality_Entrance.c` |
| `ja2/Build/Laptop/IMP Personality Entrance.h` | `src/Laptop/IMP_Personality_Entrance.h` |
| `ja2/Build/Laptop/IMP Personality Finish.c` | `src/Laptop/IMP_Personality_Finish.c` |
| `ja2/Build/Laptop/IMP Personality Finish.h` | `src/Laptop/IMP_Personality_Finish.h` |
| `ja2/Build/Laptop/IMP Personality Quiz.c` | `src/Laptop/IMP_Personality_Quiz.c` |
| `ja2/Build/Laptop/IMP Personality Quiz.h` | `src/Laptop/IMP_Personality_Quiz.h` |
| `ja2/Build/Laptop/IMP Portraits.c` | `src/Laptop/IMP_Portraits.c` |
| `ja2/Build/Laptop/IMP Portraits.h` | `src/Laptop/IMP_Portraits.h` |
| `ja2/Build/Laptop/IMP Text System.c` | `src/Laptop/IMP_Text_System.c` |
| `ja2/Build/Laptop/IMP Text System.h` | `src/Laptop/IMP_Text_System.h` |
| `ja2/Build/Laptop/IMP Voices.c` | `src/Laptop/IMP_Voices.c` |
| `ja2/Build/Laptop/IMP Voices.h` | `src/Laptop/IMP_Voices.h` |
| `ja2/Build/Laptop/Insurance Text.h` | `src/Laptop/Insurance_Text.h` |
| `ja2/Build/Laptop/Laptop All.h` | `src/Laptop/Laptop_All.h` |
| `ja2/Build/Laptop/Speck Quotes.h` | `src/Laptop/Speck_Quotes.h` |
| `ja2/Build/Laptop/Store Inventory.c` | `src/Laptop/Store_Inventory.c` |
| `ja2/Build/Laptop/Store Inventory.h` | `src/Laptop/Store_Inventory.h` |
| `ja2/Build/Laptop/aim.c` | `src/Laptop/AIM.c` |
| `ja2/Build/Laptop/aim.h` | `src/Laptop/AIM.h` |
| `ja2/Build/Laptop/email.c` | `src/Laptop/EMail.c` |
| `ja2/Build/Laptop/email.h` | `src/Laptop/EMail.h` |
| `ja2/Build/Laptop/files.c` | `src/Laptop/Files.c` |
| `ja2/Build/Laptop/files.h` | `src/Laptop/Files.h` |
| `ja2/Build/Laptop/finances.c` | `src/Laptop/Finances.c` |
| `ja2/Build/Laptop/finances.h` | `src/Laptop/Finances.h` |
| `ja2/Build/Laptop/florist Cards.c` | `src/Laptop/Florist_Cards.c` |
| `ja2/Build/Laptop/florist Cards.h` | `src/Laptop/Florist_Cards.h` |
| `ja2/Build/Laptop/florist Gallery.c` | `src/Laptop/Florist_Gallery.c` |
| `ja2/Build/Laptop/florist Gallery.h` | `src/Laptop/Florist_Gallery.h` |
| `ja2/Build/Laptop/florist Order Form.c` | `src/Laptop/Florist_Order_Form.c` |
| `ja2/Build/Laptop/florist Order Form.h` | `src/Laptop/Florist_Order_Form.h` |
| `ja2/Build/Laptop/florist.c` | `src/Laptop/Florist.c` |
| `ja2/Build/Laptop/florist.h` | `src/Laptop/Florist.h` |
| `ja2/Build/Laptop/funeral.c` | `src/Laptop/Funeral.c` |
| `ja2/Build/Laptop/funeral.h` | `src/Laptop/Funeral.h` |
| `ja2/Build/Laptop/history.c` | `src/Laptop/History.c` |
| `ja2/Build/Laptop/history.h` | `src/Laptop/History.h` |
| `ja2/Build/Laptop/insurance Comments.c` | `src/Laptop/Insurance_Comments.c` |
| `ja2/Build/Laptop/insurance Comments.h` | `src/Laptop/Insurance_Comments.h` |
| `ja2/Build/Laptop/insurance Contract.c` | `src/Laptop/Insurance_Contract.c` |
| `ja2/Build/Laptop/insurance Contract.h` | `src/Laptop/Insurance_Contract.h` |
| `ja2/Build/Laptop/insurance Info.c` | `src/Laptop/Insurance_Info.c` |
| `ja2/Build/Laptop/insurance Info.h` | `src/Laptop/Insurance_Info.h` |
| `ja2/Build/Laptop/insurance.c` | `src/Laptop/Insurance.c` |
| `ja2/Build/Laptop/insurance.h` | `src/Laptop/Insurance.h` |
| `ja2/Build/Laptop/laptop.c` | `src/Laptop/Laptop.c` |
| `ja2/Build/Laptop/laptop.h` | `src/Laptop/Laptop.h` |
| `ja2/Build/Laptop/mercs Account.c` | `src/Laptop/Mercs_Account.c` |
| `ja2/Build/Laptop/mercs Account.h` | `src/Laptop/Mercs_Account.h` |
| `ja2/Build/Laptop/mercs Files.c` | `src/Laptop/Mercs_Files.c` |
| `ja2/Build/Laptop/mercs Files.h` | `src/Laptop/Mercs_Files.h` |
| `ja2/Build/Laptop/mercs No Account.c` | `src/Laptop/Mercs_No_Account.c` |
| `ja2/Build/Laptop/mercs No Account.h` | `src/Laptop/Mercs_No_Account.h` |
| `ja2/Build/Laptop/mercs.c` | `src/Laptop/Mercs.c` |
| `ja2/Build/Laptop/mercs.h` | `src/Laptop/Mercs.h` |
| `ja2/Build/Laptop/personnel.c` | `src/Laptop/Personnel.c` |
| `ja2/Build/Laptop/personnel.h` | `src/Laptop/Personnel.h` |
| `ja2/Build/Laptop/sirtech.c` | `src/Laptop/SirTech.c` |
| `ja2/Build/Laptop/sirtech.h` | `src/Laptop/SirTech.h` |
| `ja2/Build/Loading Screen.c` | `src/Loading_Screen.c` |
| `ja2/Build/Loading Screen.h` | `src/Loading_Screen.h` |
| `ja2/Build/Options Screen.c` | `src/Options_Screen.c` |
| `ja2/Build/Options Screen.h` | `src/Options_Screen.h` |
| `ja2/Build/Res/resource.h` | `src/Res/Resource.h` |
| `ja2/Build/SCREENS.C` | `src/Screens.c` |
| `ja2/Build/SCREENS.H` | `src/Screens.h` |
| `ja2/Build/Strategic/AI Viewer.c` | `src/Strategic/AI_Viewer.c` |
| `ja2/Build/Strategic/Auto Resolve.c` | `src/Strategic/Auto_Resolve.c` |
| `ja2/Build/Strategic/Auto Resolve.h` | `src/Strategic/Auto_Resolve.h` |
| `ja2/Build/Strategic/Campaign Init.c` | `src/Strategic/Campaign_Init.c` |
| `ja2/Build/Strategic/Campaign Init.h` | `src/Strategic/Campaign_Init.h` |
| `ja2/Build/Strategic/Campaign Types.h` | `src/Strategic/Campaign_Types.h` |
| `ja2/Build/Strategic/Creature Spreading.c` | `src/Strategic/Creature_Spreading.c` |
| `ja2/Build/Strategic/Creature Spreading.h` | `src/Strategic/Creature_Spreading.h` |
| `ja2/Build/Strategic/Game Clock.c` | `src/Strategic/Game_Clock.c` |
| `ja2/Build/Strategic/Game Clock.h` | `src/Strategic/Game_Clock.h` |
| `ja2/Build/Strategic/Game Event Hook.c` | `src/Strategic/Game_Event_Hook.c` |
| `ja2/Build/Strategic/Game Event Hook.h` | `src/Strategic/Game_Event_Hook.h` |
| `ja2/Build/Strategic/Game Events.c` | `src/Strategic/Game_Events.c` |
| `ja2/Build/Strategic/Game Events.h` | `src/Strategic/Game_Events.h` |
| `ja2/Build/Strategic/Game Init.c` | `src/Strategic/Game_Init.c` |
| `ja2/Build/Strategic/Game Init.h` | `src/Strategic/Game_Init.h` |
| `ja2/Build/Strategic/Hourly Update.c` | `src/Strategic/Hourly_Update.c` |
| `ja2/Build/Strategic/Map Screen Helicopter.c` | `src/Strategic/Map_Screen_Helicopter.c` |
| `ja2/Build/Strategic/Map Screen Helicopter.h` | `src/Strategic/Map_Screen_Helicopter.h` |
| `ja2/Build/Strategic/Map Screen Interface Border.c` | `src/Strategic/Map_Screen_Interface_Border.c` |
| `ja2/Build/Strategic/Map Screen Interface Border.h` | `src/Strategic/Map_Screen_Interface_Border.h` |
| `ja2/Build/Strategic/Map Screen Interface Bottom.c` | `src/Strategic/Map_Screen_Interface_Bottom.c` |
| `ja2/Build/Strategic/Map Screen Interface Bottom.h` | `src/Strategic/Map_Screen_Interface_Bottom.h` |
| `ja2/Build/Strategic/Map Screen Interface Map Inventory.c` | `src/Strategic/Map_Screen_Interface_Map_Inventory.c` |
| `ja2/Build/Strategic/Map Screen Interface Map Inventory.h` | `src/Strategic/Map_Screen_Interface_Map_Inventory.h` |
| `ja2/Build/Strategic/Map Screen Interface Map.c` | `src/Strategic/Map_Screen_Interface_Map.c` |
| `ja2/Build/Strategic/Map Screen Interface Map.h` | `src/Strategic/Map_Screen_Interface_Map.h` |
| `ja2/Build/Strategic/Map Screen Interface TownMine Info.c` | `src/Strategic/Map_Screen_Interface_TownMine_Info.c` |
| `ja2/Build/Strategic/Map Screen Interface TownMine Info.h` | `src/Strategic/Map_Screen_Interface_TownMine_Info.h` |
| `ja2/Build/Strategic/Map Screen Interface.c` | `src/Strategic/Map_Screen_Interface.c` |
| `ja2/Build/Strategic/Map Screen Interface.h` | `src/Strategic/Map_Screen_Interface.h` |
| `ja2/Build/Strategic/Merc Contract.c` | `src/Strategic/Merc_Contract.c` |
| `ja2/Build/Strategic/Merc Contract.h` | `src/Strategic/Merc_Contract.h` |
| `ja2/Build/Strategic/Player Command.c` | `src/Strategic/Player_Command.c` |
| `ja2/Build/Strategic/Player Command.h` | `src/Strategic/Player_Command.h` |
| `ja2/Build/Strategic/PreBattle Interface.c` | `src/Strategic/PreBattle_Interface.c` |
| `ja2/Build/Strategic/PreBattle Interface.h` | `src/Strategic/PreBattle_Interface.h` |
| `ja2/Build/Strategic/Queen Command.c` | `src/Strategic/Queen_Command.c` |
| `ja2/Build/Strategic/Queen Command.h` | `src/Strategic/Queen_Command.h` |
| `ja2/Build/Strategic/Quest Debug System.c` | `src/Strategic/Quest_Debug_System.c` |
| `ja2/Build/Strategic/Quest Debug System.h` | `src/Strategic/Quest_Debug_System.h` |
| `ja2/Build/Strategic/Strategic AI.c` | `src/Strategic/Strategic_AI.c` |
| `ja2/Build/Strategic/Strategic AI.h` | `src/Strategic/Strategic_AI.h` |
| `ja2/Build/Strategic/Strategic All.h` | `src/Strategic/Strategic_All.h` |
| `ja2/Build/Strategic/Strategic Event Handler.c` | `src/Strategic/Strategic_Event_Handler.c` |
| `ja2/Build/Strategic/Strategic Event Handler.h` | `src/Strategic/Strategic_Event_Handler.h` |
| `ja2/Build/Strategic/Strategic Merc Handler.c` | `src/Strategic/Strategic_Merc_Handler.c` |
| `ja2/Build/Strategic/Strategic Merc Handler.h` | `src/Strategic/Strategic_Merc_Handler.h` |
| `ja2/Build/Strategic/Strategic Mines.c` | `src/Strategic/Strategic_Mines.c` |
| `ja2/Build/Strategic/Strategic Mines.h` | `src/Strategic/Strategic_Mines.h` |
| `ja2/Build/Strategic/Strategic Movement Costs.c` | `src/Strategic/Strategic_Movement_Costs.c` |
| `ja2/Build/Strategic/Strategic Movement.c` | `src/Strategic/Strategic_Movement.c` |
| `ja2/Build/Strategic/Strategic Movement.h` | `src/Strategic/Strategic_Movement.h` |
| `ja2/Build/Strategic/Strategic Pathing.c` | `src/Strategic/Strategic_Pathing.c` |
| `ja2/Build/Strategic/Strategic Pathing.h` | `src/Strategic/Strategic_Pathing.h` |
| `ja2/Build/Strategic/Strategic Status.c` | `src/Strategic/Strategic_Status.c` |
| `ja2/Build/Strategic/Strategic Status.h` | `src/Strategic/Strategic_Status.h` |
| `ja2/Build/Strategic/Strategic Town Loyalty.c` | `src/Strategic/Strategic_Town_Loyalty.c` |
| `ja2/Build/Strategic/Strategic Town Loyalty.h` | `src/Strategic/Strategic_Town_Loyalty.h` |
| `ja2/Build/Strategic/Strategic Turns.c` | `src/Strategic/Strategic_Turns.c` |
| `ja2/Build/Strategic/Strategic Turns.h` | `src/Strategic/Strategic_Turns.h` |
| `ja2/Build/Strategic/Town Militia.c` | `src/Strategic/Town_Militia.c` |
| `ja2/Build/Strategic/Town Militia.h` | `src/Strategic/Town_Militia.h` |
| `ja2/Build/Strategic/mapscreen.c` | `src/Strategic/MapScreen.c` |
| `ja2/Build/Strategic/mapscreen.h` | `src/Strategic/MapScreen.h` |
| `ja2/Build/Strategic/strategic town reputation.c` | `src/Strategic/Strategic_Town_Reputation.c` |
| `ja2/Build/Strategic/strategic town reputation.h` | `src/Strategic/Strategic_Town_Reputation.h` |
| `ja2/Build/Strategic/strategic.c` | `src/Strategic/Strategic.c` |
| `ja2/Build/Strategic/strategic.h` | `src/Strategic/Strategic.h` |
| `ja2/Build/Strategic/strategicmap.c` | `src/Strategic/StrategicMap.c` |
| `ja2/Build/Strategic/strategicmap.h` | `src/Strategic/StrategicMap.h` |
| `ja2/Build/Sys Globals.c` | `src/Sys_Globals.c` |
| `ja2/Build/Sys Globals.h` | `src/Sys_Globals.h` |
| `ja2/Build/Tactical/Action Items.h` | `src/Tactical/Action_Items.h` |
| `ja2/Build/Tactical/Air Raid.c` | `src/Tactical/Air_Raid.c` |
| `ja2/Build/Tactical/Air Raid.h` | `src/Tactical/Air_Raid.h` |
| `ja2/Build/Tactical/Animation Cache.c` | `src/Tactical/Animation_Cache.c` |
| `ja2/Build/Tactical/Animation Cache.h` | `src/Tactical/Animation_Cache.h` |
| `ja2/Build/Tactical/Animation Control.c` | `src/Tactical/Animation_Control.c` |
| `ja2/Build/Tactical/Animation Control.h` | `src/Tactical/Animation_Control.h` |
| `ja2/Build/Tactical/Animation Data.c` | `src/Tactical/Animation_Data.c` |
| `ja2/Build/Tactical/Animation Data.h` | `src/Tactical/Animation_Data.h` |
| `ja2/Build/Tactical/Arms Dealer Init.c` | `src/Tactical/Arms_Dealer_Init.c` |
| `ja2/Build/Tactical/Arms Dealer Init.h` | `src/Tactical/Arms_Dealer_Init.h` |
| `ja2/Build/Tactical/Auto Bandage.c` | `src/Tactical/Auto_Bandage.c` |
| `ja2/Build/Tactical/Auto Bandage.h` | `src/Tactical/Auto_Bandage.h` |
| `ja2/Build/Tactical/Civ Quotes.c` | `src/Tactical/Civ_Quotes.c` |
| `ja2/Build/Tactical/Civ Quotes.h` | `src/Tactical/Civ_Quotes.h` |
| `ja2/Build/Tactical/Dialogue Control.c` | `src/Tactical/Dialogue_Control.c` |
| `ja2/Build/Tactical/Dialogue Control.h` | `src/Tactical/Dialogue_Control.h` |
| `ja2/Build/Tactical/Drugs And Alcohol.c` | `src/Tactical/Drugs_And_Alcohol.c` |
| `ja2/Build/Tactical/Drugs And Alcohol.h` | `src/Tactical/Drugs_And_Alcohol.h` |
| `ja2/Build/Tactical/End Game.c` | `src/Tactical/End_Game.c` |
| `ja2/Build/Tactical/End Game.h` | `src/Tactical/End_Game.h` |
| `ja2/Build/Tactical/Enemy Soldier Save.c` | `src/Tactical/Enemy_Soldier_Save.c` |
| `ja2/Build/Tactical/Enemy Soldier Save.h` | `src/Tactical/Enemy_Soldier_Save.h` |
| `ja2/Build/Tactical/GAP.C` | `src/Tactical/Gap.c` |
| `ja2/Build/Tactical/GAP.H` | `src/Tactical/Gap.h` |
| `ja2/Build/Tactical/Handle Doors.c` | `src/Tactical/Handle_Doors.c` |
| `ja2/Build/Tactical/Handle Doors.h` | `src/Tactical/Handle_Doors.h` |
| `ja2/Build/Tactical/Handle Items.c` | `src/Tactical/Handle_Items.c` |
| `ja2/Build/Tactical/Handle Items.h` | `src/Tactical/Handle_Items.h` |
| `ja2/Build/Tactical/Handle UI Plan.c` | `src/Tactical/Handle_UI_Plan.c` |
| `ja2/Build/Tactical/Handle UI Plan.h` | `src/Tactical/Handle_UI_Plan.h` |
| `ja2/Build/Tactical/Handle UI.c` | `src/Tactical/Handle_UI.c` |
| `ja2/Build/Tactical/Handle UI.h` | `src/Tactical/Handle_UI.h` |
| `ja2/Build/Tactical/Interface Control.c` | `src/Tactical/Interface_Control.c` |
| `ja2/Build/Tactical/Interface Control.h` | `src/Tactical/Interface_Control.h` |
| `ja2/Build/Tactical/Interface Cursors.c` | `src/Tactical/Interface_Cursors.c` |
| `ja2/Build/Tactical/Interface Cursors.h` | `src/Tactical/Interface_Cursors.h` |
| `ja2/Build/Tactical/Interface Dialogue.c` | `src/Tactical/Interface_Dialogue.c` |
| `ja2/Build/Tactical/Interface Items.c` | `src/Tactical/Interface_Items.c` |
| `ja2/Build/Tactical/Interface Items.h` | `src/Tactical/Interface_Items.h` |
| `ja2/Build/Tactical/Interface Panels.c` | `src/Tactical/Interface_Panels.c` |
| `ja2/Build/Tactical/Interface Panels.h` | `src/Tactical/Interface_Panels.h` |
| `ja2/Build/Tactical/Interface Utils.c` | `src/Tactical/Interface_Utils.c` |
| `ja2/Build/Tactical/Interface Utils.h` | `src/Tactical/Interface_Utils.h` |
| `ja2/Build/Tactical/Inventory Choosing.c` | `src/Tactical/Inventory_Choosing.c` |
| `ja2/Build/Tactical/Inventory Choosing.h` | `src/Tactical/Inventory_Choosing.h` |
| `ja2/Build/Tactical/Item Types.h` | `src/Tactical/Item_Types.h` |
| `ja2/Build/Tactical/Map Information.c` | `src/Tactical/Map_Information.c` |
| `ja2/Build/Tactical/Map Information.h` | `src/Tactical/Map_Information.h` |
| `ja2/Build/Tactical/Merc Entering.c` | `src/Tactical/Merc_Entering.c` |
| `ja2/Build/Tactical/Merc Hiring.c` | `src/Tactical/Merc_Hiring.c` |
| `ja2/Build/Tactical/Merc Hiring.h` | `src/Tactical/Merc_Hiring.h` |
| `ja2/Build/Tactical/Militia Control.c` | `src/Tactical/Militia_Control.c` |
| `ja2/Build/Tactical/Militia Control.h` | `src/Tactical/Militia_Control.h` |
| `ja2/Build/Tactical/Overhead Types.h` | `src/Tactical/Overhead_Types.h` |
| `ja2/Build/Tactical/PATHAI.C` | `src/Tactical/PathAI.c` |
| `ja2/Build/Tactical/PATHAI.H` | `src/Tactical/PathAI.h` |
| `ja2/Build/Tactical/QARRAY.C` | `src/Tactical/QArray.c` |
| `ja2/Build/Tactical/Real Time Input.c` | `src/Tactical/Real_Time_Input.c` |
| `ja2/Build/Tactical/Rotting Corpses.c` | `src/Tactical/Rotting_Corpses.c` |
| `ja2/Build/Tactical/Rotting Corpses.h` | `src/Tactical/Rotting_Corpses.h` |
| `ja2/Build/Tactical/ShopKeeper Interface.c` | `src/Tactical/ShopKeeper_Interface.c` |
| `ja2/Build/Tactical/ShopKeeper Interface.h` | `src/Tactical/ShopKeeper_Interface.h` |
| `ja2/Build/Tactical/ShopKeeper Quotes.h` | `src/Tactical/ShopKeeper_Quotes.h` |
| `ja2/Build/Tactical/Soldier Add.c` | `src/Tactical/Soldier_Add.c` |
| `ja2/Build/Tactical/Soldier Add.h` | `src/Tactical/Soldier_Add.h` |
| `ja2/Build/Tactical/Soldier Ani.c` | `src/Tactical/Soldier_Ani.c` |
| `ja2/Build/Tactical/Soldier Ani.h` | `src/Tactical/Soldier_Ani.h` |
| `ja2/Build/Tactical/Soldier Control.c` | `src/Tactical/Soldier_Control.c` |
| `ja2/Build/Tactical/Soldier Control.h` | `src/Tactical/Soldier_Control.h` |
| `ja2/Build/Tactical/Soldier Create.c` | `src/Tactical/Soldier_Create.c` |
| `ja2/Build/Tactical/Soldier Create.h` | `src/Tactical/Soldier_Create.h` |
| `ja2/Build/Tactical/Soldier Find.c` | `src/Tactical/Soldier_Find.c` |
| `ja2/Build/Tactical/Soldier Find.h` | `src/Tactical/Soldier_Find.h` |
| `ja2/Build/Tactical/Soldier Functions.h` | `src/Tactical/Soldier_Functions.h` |
| `ja2/Build/Tactical/Soldier Init List.c` | `src/Tactical/Soldier_Init_List.c` |
| `ja2/Build/Tactical/Soldier Init List.h` | `src/Tactical/Soldier_Init_List.h` |
| `ja2/Build/Tactical/Soldier Profile.c` | `src/Tactical/Soldier_Profile.c` |
| `ja2/Build/Tactical/Soldier Profile.h` | `src/Tactical/Soldier_Profile.h` |
| `ja2/Build/Tactical/Soldier Tile.c` | `src/Tactical/Soldier_Tile.c` |
| `ja2/Build/Tactical/Soldier macros.h` | `src/Tactical/Soldier_Macros.h` |
| `ja2/Build/Tactical/Spread Burst.c` | `src/Tactical/Spread_Burst.c` |
| `ja2/Build/Tactical/Spread burst.h` | `src/Tactical/Spread_Burst.h` |
| `ja2/Build/Tactical/Strategic Exit GUI.c` | `src/Tactical/Strategic_Exit_GUI.c` |
| `ja2/Build/Tactical/Strategic Exit GUI.h` | `src/Tactical/Strategic_Exit_GUI.h` |
| `ja2/Build/Tactical/Structure Wrap.c` | `src/Tactical/Structure_Wrap.c` |
| `ja2/Build/Tactical/Structure Wrap.h` | `src/Tactical/Structure_Wrap.h` |
| `ja2/Build/Tactical/Tactical All.h` | `src/Tactical/Tactical_All.h` |
| `ja2/Build/Tactical/Tactical Save.c` | `src/Tactical/Tactical_Save.c` |
| `ja2/Build/Tactical/Tactical Save.h` | `src/Tactical/Tactical_Save.h` |
| `ja2/Build/Tactical/Tactical Turns.c` | `src/Tactical/Tactical_Turns.c` |
| `ja2/Build/Tactical/Tactical Turns.h` | `src/Tactical/Tactical_Turns.h` |
| `ja2/Build/Tactical/Turn Based Input.c` | `src/Tactical/Turn_Based_Input.c` |
| `ja2/Build/Tactical/UI Cursors.c` | `src/Tactical/UI_Cursors.c` |
| `ja2/Build/Tactical/UI Cursors.h` | `src/Tactical/UI_Cursors.h` |
| `ja2/Build/Tactical/World Items.c` | `src/Tactical/World_Items.c` |
| `ja2/Build/Tactical/World Items.h` | `src/Tactical/World_Items.h` |
| `ja2/Build/Tactical/bullets.c` | `src/Tactical/Bullets.c` |
| `ja2/Build/Tactical/faces.h` | `src/Tactical/Faces.h` |
| `ja2/Build/Tactical/fov.c` | `src/Tactical/FOV.c` |
| `ja2/Build/Tactical/fov.h` | `src/Tactical/FOV.h` |
| `ja2/Build/Tactical/interface Dialogue.h` | `src/Tactical/Interface_Dialogue.h` |
| `ja2/Build/Tactical/merc entering.h` | `src/Tactical/Merc_Entering.h` |
| `ja2/Build/Tactical/opplist.c` | `src/Tactical/OppList.c` |
| `ja2/Build/Tactical/opplist.h` | `src/Tactical/OppList.h` |
| `ja2/Build/Tactical/qarray.h` | `src/Tactical/QArray.h` |
| `ja2/Build/Tactical/rt time defines.h` | `src/Tactical/RT_Time_Defines.h` |
| `ja2/Build/Tactical/soldier profile type.h` | `src/Tactical/Soldier_Profile_Type.h` |
| `ja2/Build/Tactical/soldier tile.h` | `src/Tactical/Soldier_Tile.h` |
| `ja2/Build/TacticalAI/AI All.h` | `src/TacticalAI/AI_All.h` |
| `ja2/Build/TacticalAI/ai.h` | `src/TacticalAI/AI.h` |
| `ja2/Build/TileEngine/Ambient Control.c` | `src/TileEngine/Ambient_Control.c` |
| `ja2/Build/TileEngine/Ambient Control.h` | `src/TileEngine/Ambient_Control.h` |
| `ja2/Build/TileEngine/Ambient Types.h` | `src/TileEngine/Ambient_Types.h` |
| `ja2/Build/TileEngine/Exit Grids.c` | `src/TileEngine/Exit_Grids.c` |
| `ja2/Build/TileEngine/Exit Grids.h` | `src/TileEngine/Exit_Grids.h` |
| `ja2/Build/TileEngine/Explosion Control.c` | `src/TileEngine/Explosion_Control.c` |
| `ja2/Build/TileEngine/Explosion Control.h` | `src/TileEngine/Explosion_Control.h` |
| `ja2/Build/TileEngine/Fog Of War.c` | `src/TileEngine/Fog_Of_War.c` |
| `ja2/Build/TileEngine/Fog Of War.h` | `src/TileEngine/Fog_Of_War.h` |
| `ja2/Build/TileEngine/Interactive Tiles.c` | `src/TileEngine/Interactive_Tiles.c` |
| `ja2/Build/TileEngine/Interactive Tiles.h` | `src/TileEngine/Interactive_Tiles.h` |
| `ja2/Build/TileEngine/Isometric Utils.c` | `src/TileEngine/Isometric_Utils.c` |
| `ja2/Build/TileEngine/Isometric Utils.h` | `src/TileEngine/Isometric_Utils.h` |
| `ja2/Build/TileEngine/Map Edgepoints.c` | `src/TileEngine/Map_Edgepoints.c` |
| `ja2/Build/TileEngine/Map Edgepoints.h` | `src/TileEngine/Map_Edgepoints.h` |
| `ja2/Build/TileEngine/Radar Screen.c` | `src/TileEngine/Radar_Screen.c` |
| `ja2/Build/TileEngine/Radar Screen.h` | `src/TileEngine/Radar_Screen.h` |
| `ja2/Build/TileEngine/Render Dirty.c` | `src/TileEngine/Render_Dirty.c` |
| `ja2/Build/TileEngine/Render Dirty.h` | `src/TileEngine/Render_Dirty.h` |
| `ja2/Build/TileEngine/Render Fun.c` | `src/TileEngine/Render_Fun.c` |
| `ja2/Build/TileEngine/Render Fun.h` | `src/TileEngine/Render_Fun.h` |
| `ja2/Build/TileEngine/Render Z.c` | `src/TileEngine/Render_Z.c` |
| `ja2/Build/TileEngine/Shade Table Util.c` | `src/TileEngine/Shade_Table_Util.c` |
| `ja2/Build/TileEngine/Shade Table Util.h` | `src/TileEngine/Shade_Table_Util.h` |
| `ja2/Build/TileEngine/Simple Render Utils.c` | `src/TileEngine/Simple_Render_Utils.c` |
| `ja2/Build/TileEngine/Simple Render Utils.h` | `src/TileEngine/Simple_Render_Utils.h` |
| `ja2/Build/TileEngine/Structure Internals.h` | `src/TileEngine/Structure_Internals.h` |
| `ja2/Build/TileEngine/Tactical Placement GUI.c` | `src/TileEngine/Tactical_Placement_GUI.c` |
| `ja2/Build/TileEngine/Tactical Placement GUI.h` | `src/TileEngine/Tactical_Placement_GUI.h` |
| `ja2/Build/TileEngine/Tile Animation.c` | `src/TileEngine/Tile_Animation.c` |
| `ja2/Build/TileEngine/Tile Animation.h` | `src/TileEngine/Tile_Animation.h` |
| `ja2/Build/TileEngine/Tile Cache.c` | `src/TileEngine/Tile_Cache.c` |
| `ja2/Build/TileEngine/Tile Cache.h` | `src/TileEngine/Tile_Cache.h` |
| `ja2/Build/TileEngine/Tile Surface.c` | `src/TileEngine/Tile_Surface.c` |
| `ja2/Build/TileEngine/Tile Surface.h` | `src/TileEngine/Tile_Surface.h` |
| `ja2/Build/TileEngine/TileEngine All.h` | `src/TileEngine/TileEngine_All.h` |
| `ja2/Build/TileEngine/World Tileset Enums.h` | `src/TileEngine/World_Tileset_Enums.h` |
| `ja2/Build/TileEngine/environment.c` | `src/TileEngine/Environment.c` |
| `ja2/Build/TileEngine/environment.h` | `src/TileEngine/Environment.h` |
| `ja2/Build/TileEngine/lighting.c` | `src/TileEngine/Lighting.c` |
| `ja2/Build/TileEngine/lighting.h` | `src/TileEngine/Lighting.h` |
| `ja2/Build/TileEngine/overhead map.c` | `src/TileEngine/Overhead_Map.c` |
| `ja2/Build/TileEngine/overhead map.h` | `src/TileEngine/Overhead_Map.h` |
| `ja2/Build/TileEngine/phys math.c` | `src/TileEngine/Phys_Math.c` |
| `ja2/Build/TileEngine/phys math.h` | `src/TileEngine/Phys_Math.h` |
| `ja2/Build/TileEngine/physics.c` | `src/TileEngine/Physics.c` |
| `ja2/Build/TileEngine/physics.h` | `src/TileEngine/Physics.h` |
| `ja2/Build/TileEngine/pits.c` | `src/TileEngine/Pits.c` |
| `ja2/Build/TileEngine/pits.h` | `src/TileEngine/Pits.h` |
| `ja2/Build/TileEngine/renderworld.c` | `src/TileEngine/RenderWorld.c` |
| `ja2/Build/TileEngine/renderworld.h` | `src/TileEngine/RenderWorld.h` |
| `ja2/Build/TileEngine/structure.c` | `src/TileEngine/Structure.c` |
| `ja2/Build/TileEngine/structure.h` | `src/TileEngine/Structure.h` |
| `ja2/Build/TileEngine/sysutil.c` | `src/TileEngine/SysUtil.c` |
| `ja2/Build/TileEngine/sysutil.h` | `src/TileEngine/SysUtil.h` |
| `ja2/Build/TileEngine/tiledef.c` | `src/TileEngine/TileDef.c` |
| `ja2/Build/TileEngine/tiledef.h` | `src/TileEngine/TileDef.h` |
| `ja2/Build/TileEngine/worlddef.c` | `src/TileEngine/WorldDef.c` |
| `ja2/Build/TileEngine/worlddef.h` | `src/TileEngine/WorldDef.h` |
| `ja2/Build/TileEngine/worldman.c` | `src/TileEngine/WorldMan.c` |
| `ja2/Build/TileEngine/worldman.h` | `src/TileEngine/WorldMan.h` |
| `ja2/Build/Utils/Animated ProgressBar.c` | `src/Utils/Animated_ProgressBar.c` |
| `ja2/Build/Utils/Animated ProgressBar.h` | `src/Utils/Animated_ProgressBar.h` |
| `ja2/Build/Utils/Debug Control.c` | `src/Utils/Debug_Control.c` |
| `ja2/Build/Utils/Debug Control.h` | `src/Utils/Debug_Control.h` |
| `ja2/Build/Utils/Encrypted File.c` | `src/Utils/Encrypted_File.c` |
| `ja2/Build/Utils/Encrypted File.h` | `src/Utils/Encrypted_File.h` |
| `ja2/Build/Utils/Event Manager.c` | `src/Utils/Event_Manager.c` |
| `ja2/Build/Utils/Event Manager.h` | `src/Utils/Event_Manager.h` |
| `ja2/Build/Utils/Event Pump.c` | `src/Utils/Event_Pump.c` |
| `ja2/Build/Utils/Event Pump.h` | `src/Utils/Event_Pump.h` |
| `ja2/Build/Utils/Font Control.c` | `src/Utils/Font_Control.c` |
| `ja2/Build/Utils/Font Control.h` | `src/Utils/Font_Control.h` |
| `ja2/Build/Utils/Multi Language Graphic Utils.c` | `src/Utils/Multi_Language_Graphic_Utils.c` |
| `ja2/Build/Utils/Multi Language Graphic Utils.h` | `src/Utils/Multi_Language_Graphic_Utils.h` |
| `ja2/Build/Utils/Multilingual Text Code Generator.c` | `src/Utils/Multilingual_Text_Code_Generator.c` |
| `ja2/Build/Utils/Multilingual Text Code Generator.h` | `src/Utils/Multilingual_Text_Code_Generator.h` |
| `ja2/Build/Utils/Music Control.c` | `src/Utils/Music_Control.c` |
| `ja2/Build/Utils/Music Control.h` | `src/Utils/Music_Control.h` |
| `ja2/Build/Utils/Quantize Wrap.cpp` | `src/Utils/Quantize_Wrap.c` |
| `ja2/Build/Utils/Quantize Wrap.h` | `src/Utils/Quantize_Wrap.h` |
| `ja2/Build/Utils/Quantize.cpp` | `src/Utils/Quantize.c` |
| `ja2/Build/Utils/Sound Control.c` | `src/Utils/Sound_Control.c` |
| `ja2/Build/Utils/Sound Control.h` | `src/Utils/Sound_Control.h` |
| `ja2/Build/Utils/Text Input.c` | `src/Utils/Text_Input.c` |
| `ja2/Build/Utils/Text Input.h` | `src/Utils/Text_Input.h` |
| `ja2/Build/Utils/Text Utils.c` | `src/Utils/Text_Utils.c` |
| `ja2/Build/Utils/Timer Control.c` | `src/Utils/Timer_Control.c` |
| `ja2/Build/Utils/Timer Control.h` | `src/Utils/Timer_Control.h` |
| `ja2/Build/Utils/Utils All.h` | `src/Utils/Utils_All.h` |
| `ja2/Build/Utils/_Ja25EnglishText.c` | `src/Utils/_JA25EnglishText.c` |
| `ja2/Build/Utils/_Ja25EnglishText.h` | `src/Utils/_JA25EnglishText.h` |
| `ja2/Build/Utils/_Ja25GermanText.c` | `src/Utils/_JA25GermanText.c` |
| `ja2/Build/Utils/_Ja25GermanText.h` | `src/Utils/_JA25GermanText.h` |
| `ja2/Build/Utils/maputility.h` | `src/Utils/MapUtility.h` |
| `ja2/Build/Utils/message.c` | `src/Utils/Message.c` |
| `ja2/Build/Utils/message.h` | `src/Utils/Message.h` |
| `ja2/Build/aniviewscreen.c` | `src/AniViewScreen.c` |
| `ja2/Build/builddefines.h` | `src/BuildDefines.h` |
| `ja2/Build/gameloop.c` | `src/GameLoop.c` |
| `ja2/Build/gameloop.h` | `src/GameLoop.h` |
| `ja2/Build/gamescreen.c` | `src/GameScreen.c` |
| `ja2/Build/gamescreen.h` | `src/GameScreen.h` |
| `ja2/Build/ja2.h` | `src/JA2.h` |
| `ja2/Build/jascreens.c` | `src/JAScreens.c` |
| `ja2/Build/jascreens.h` | `src/JAScreens.h` |
| `ja2/Build/local.h` | `src/Local.h` |
| `ja2/Build/mainmenuscreen.h` | `src/MainMenuScreen.h` |
| `ja2/Build/resource.h` | `src/Resource.h` |
| `ja2/Build/screenids.h` | `src/ScreenIDs.h` |
