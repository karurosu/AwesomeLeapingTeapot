/************************************************************************************

Filename    :   Win32_OculusRoomTiny.cpp
Content     :   First-person view test application for Oculus Rift
Created     :   October 4, 2012
Authors     :   Michael Antonov, Andrew Reisse

Copyright   :   Copyright 2012 Oculus, Inc. All Rights reserved.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

*************************************************************************************/

#include "Win32_OculusRoomTiny.h"
#include "RenderTiny_D3D1X_Device.h"

//-------------------------------------------------------------------------------------
// ***** OculusRoomTiny Class

// Static pApp simplifies routing the window function.
OculusRoomTinyApp* OculusRoomTinyApp::pApp = 0;


OculusRoomTinyApp::OculusRoomTinyApp(HINSTANCE hinst)
    : pRender(0),
      LastUpdate(0),
            
      // Win32
      hWnd(NULL),
      hInstance(hinst), Quit(0), MouseCaptured(true),    
      hXInputModule(0), pXInputGetState(0),
      
      // Initial location
      EyePos(0.0f, 1.6f, -5.0f),
      EyeYaw(YawInitial), EyePitch(0), EyeRoll(0),
      LastSensorYaw(0),
      SConfig(),
      PostProcess(PostProcess_Distortion),
      ShiftDown(false),
      ControlDown(false)
{
    pApp = this;

    Width  = 1280;
    Height = 800;

    StartupTicks = OVR::Timer::GetTicks();
    LastPadPacketNo = 0;
   
    MoveForward   = MoveBack = MoveLeft = MoveRight = 0;
    GamepadMove   = Vector3f(0);
    GamepadRotate = Vector3f(0);

	m_fFrameScale = 0.001;
	m_fGestureScale = 100;
}

OculusRoomTinyApp::~OculusRoomTinyApp()
{
	RemoveHandlerFromDevices();
    pSensor.Clear();
    pHMD.Clear();
    destroyWindow();
    pApp = 0;
}


int OculusRoomTinyApp::OnStartup(const char* args)
{
    OVR_UNUSED(args);


    // *** Oculus HMD & Sensor Initialization

    // Create DeviceManager and first available HMDDevice from it.
    // Sensor object is created from the HMD, to ensure that it is on the
    // correct device.

    pManager = *DeviceManager::Create();

	// We'll handle it's messages in this case.
	pManager->SetMessageHandler(this);


    int         detectionResult = IDCONTINUE;
    const char* detectionMessage;

    do 
    {
        // Release Sensor/HMD in case this is a retry.
        pSensor.Clear();
        pHMD.Clear();
        RenderParams.MonitorName.Clear();

        pHMD  = *pManager->EnumerateDevices<HMDDevice>().CreateDevice();
        if (pHMD)
        {
            pSensor = *pHMD->GetSensor();

            // This will initialize HMDInfo with information about configured IPD,
            // screen size and other variables needed for correct projection.
            // We pass HMD DisplayDeviceName into the renderer to select the
            // correct monitor in full-screen mode.
            if (pHMD->GetDeviceInfo(&HMDInfo))
            {            
                RenderParams.MonitorName = HMDInfo.DisplayDeviceName;
                RenderParams.DisplayId = HMDInfo.DisplayId;
                SConfig.SetHMDInfo(HMDInfo);
            }
        }
        else
        {            
            // If we didn't detect an HMD, try to create the sensor directly.
            // This is useful for debugging sensor interaction; it is not needed in
            // a shipping app.
            pSensor = *pManager->EnumerateDevices<SensorDevice>().CreateDevice();
        }


        // If there was a problem detecting the Rift, display appropriate message.
        detectionResult  = IDCONTINUE;        

        if (!pHMD && !pSensor)
            detectionMessage = "Oculus Rift not detected.";
        else if (!pHMD)
            detectionMessage = "Oculus Sensor detected; HMD Display not detected.";
        else if (!pSensor)
            detectionMessage = "Oculus HMD Display detected; Sensor not detected.";
        else if (HMDInfo.DisplayDeviceName[0] == '\0')
            detectionMessage = "Oculus Sensor detected; HMD display EDID not detected.";
        else
            detectionMessage = 0;

        if (detectionMessage)
        {
            String messageText(detectionMessage);
            messageText += "\n\n"
                           "Press 'Try Again' to run retry detection.\n"
                           "Press 'Continue' to run full-screen anyway.";

            detectionResult = ::MessageBoxA(0, messageText.ToCStr(), "Oculus Rift Detection",
                                            MB_CANCELTRYCONTINUE|MB_ICONWARNING);

            if (detectionResult == IDCANCEL)
                return 1;
        }

    } while (detectionResult != IDCONTINUE);

    
    if (HMDInfo.HResolution > 0)
    {
        Width  = HMDInfo.HResolution;
        Height = HMDInfo.VResolution;
    }


    if (!setupWindow())
        return 1;
    
    if (pSensor)
    {
        // We need to attach sensor to SensorFusion object for it to receive 
        // body frame messages and update orientation. SFusion.GetOrientation() 
        // is used in OnIdle() to orient the view.
        SFusion.AttachToSensor(pSensor);
        SFusion.SetDelegateMessageHandler(this);
        SFusion.SetPredictionEnabled(true);
    }

    
    // *** Initialize Rendering
   
    // Enable multi-sampling by default.
    RenderParams.Multisample = 4;
    RenderParams.Fullscreen  = true;

    // Setup Graphics.
    pRender = *RenderTiny::D3D10::RenderDevice::CreateDevice(RenderParams, (void*)hWnd);
    if (!pRender)
        return 1;


    // *** Configure Stereo settings.

    SConfig.SetFullViewport(Viewport(0,0, Width, Height));
    SConfig.SetStereoMode(Stereo_LeftRight_Multipass);

    // Configure proper Distortion Fit.
    // For 7" screen, fit to touch left side of the view, leaving a bit of invisible
    // screen on the top (saves on rendering cost).
    // For smaller screens (5.5"), fit to the top.
    if (HMDInfo.HScreenSize > 0.0f)
    {
        if (HMDInfo.HScreenSize > 0.140f) // 7"
            SConfig.SetDistortionFitPointVP(-1.0f, 0.0f);
        else
            SConfig.SetDistortionFitPointVP(0.0f, 1.0f);
    }

    pRender->SetSceneRenderScale(SConfig.GetDistortionScale());

    SConfig.Set2DAreaFov(DegreeToRad(85.0f));


    // *** Populate Room Scene

    // This creates lights and models.
	PopulateRoomScene(&Scene, pRender, walls);

	teapot = AddTeapot(&Scene, pRender);
	//teapot->SetPosition(Vector3f(0,-5,25));
	teapot->SetPosition(Vector3f(0,1,30));

	body = new Container();
	Container *handOrigin = new Container();
	handOrigin->SetPosition(Vector3f(0.0,0.0,0.4));
	((Container*)body)->Add(handOrigin);

	leftHand = CreateHand(&Scene, pRender, Vector3f(0.0,0.0,0.0));
	handOrigin->Add(leftHand);

	rightHand = CreateHand(&Scene, pRender, Vector3f(0.0,0.0,0.0));
	handOrigin->Add(rightHand);

	forwardBtn = CreateButton(&Scene, pRender, Vector3f(-0.5,0.5,0.5));
	backWardBtn = CreateButton(&Scene, pRender, Vector3f(-0.5,0.2,0.5));
	
	handOrigin->Add(forwardBtn);
	handOrigin->Add(backWardBtn);

	Scene.World.Add(body);

    LastUpdate = GetAppTime();

	leapLeftHand = Leap::Hand();
	leapRightHand = Leap::Hand();

	/*
	if (s_controller.isConnected()) {
		s_controller.enableGesture(Leap::Gesture::TYPE_CIRCLE);
		s_controller.enableGesture(Leap::Gesture::TYPE_SWIPE);
	}*/

	gestureEnabled = false;
	currentGesture = IdleState;

    return 0;
}

void OculusRoomTinyApp::OnMessage(const Message& msg)
{
	if (msg.Type == Message_DeviceAdded && msg.pDevice == pManager)
	{
		LogText("DeviceManager reported device added.\n");
	}
	else if (msg.Type == Message_DeviceRemoved && msg.pDevice == pManager)
	{
		LogText("DeviceManager reported device removed.\n");
	}
	else if (msg.Type == Message_DeviceAdded && msg.pDevice == pSensor)
	{
		LogText("Sensor reported device added.\n");
	}
	else if (msg.Type == Message_DeviceRemoved && msg.pDevice == pSensor)
	{
		LogText("Sensor reported device removed.\n");
	}
}


void OculusRoomTinyApp::OnGamepad(float padLx, float padLy, float padRx, float padRy)
{
    GamepadMove   = Vector3f(padLx * padLx * (padLx > 0 ? 1 : -1),
                             0,
                             padLy * padLy * (padLy > 0 ? -1 : 1));
    GamepadRotate = Vector3f(2 * padRx, -2 * padRy, 0);
}

void OculusRoomTinyApp::OnMouseMove(int x, int y, int modifiers)
{
    OVR_UNUSED(modifiers);

    // Mouse motion here is always relative.
    int         dx = x, dy = y; 
    const float maxPitch = ((3.1415f/2)*0.98f);

    // Apply to rotation. Subtract for right body frame rotation,
    // since yaw rotation is positive CCW when looking down on XZ plane.
    EyeYaw   -= (Sensitivity * dx)/ 360.0f;

    if (!pSensor)
    {
        EyePitch -= (Sensitivity * dy)/ 360.0f;
        
        if (EyePitch > maxPitch)
            EyePitch = maxPitch;
        if (EyePitch < -maxPitch)
            EyePitch = -maxPitch;
    }    
}

void OculusRoomTinyApp::OnKey(unsigned vk, bool down)
{
    switch (vk)
    {
    case 'Q':
        if (down && ControlDown)
            Quit = true;
        break;
    case VK_ESCAPE:
        if (!down)
            Quit = true;
        break;

    // Handle player movement keys.
    // We just update movement state here, while the actual translation is done in OnIdle()
    // based on time.
    case 'W':      MoveForward = down ? (MoveForward | 1) : (MoveForward & ~1); break;
    case 'S':      MoveBack    = down ? (MoveBack    | 1) : (MoveBack    & ~1); break;
    case 'A':      MoveLeft    = down ? (MoveLeft    | 1) : (MoveLeft    & ~1); break;
    case 'D':      MoveRight   = down ? (MoveRight   | 1) : (MoveRight   & ~1); break;
    case VK_UP:    MoveForward = down ? (MoveForward | 2) : (MoveForward & ~2); break;
    case VK_DOWN:  MoveBack    = down ? (MoveBack    | 2) : (MoveBack    & ~2); break;

    case 'R':
        SFusion.Reset();
        break;
    
    case 'P':
        if (down)
        {
            // Toggle chromatic aberration correction on/off.
            RenderDevice::PostProcessShader shader = pRender->GetPostProcessShader();

            if (shader == RenderDevice::PostProcessShader_Distortion)
            {
                pRender->SetPostProcessShader(RenderDevice::PostProcessShader_DistortionAndChromAb);                
            }
            else if (shader == RenderDevice::PostProcessShader_DistortionAndChromAb)
            {
                pRender->SetPostProcessShader(RenderDevice::PostProcessShader_Distortion);                
            }
            else
                OVR_ASSERT(false);
        }
        break;

    // Switch rendering modes/distortion.
    case VK_F1:
        SConfig.SetStereoMode(Stereo_None);
        PostProcess = PostProcess_None;
        break;
    case VK_F2:
        SConfig.SetStereoMode(Stereo_LeftRight_Multipass);
        PostProcess = PostProcess_None;
        break;
    case VK_F3:
        SConfig.SetStereoMode(Stereo_LeftRight_Multipass);
        PostProcess = PostProcess_Distortion;
        break;

    // Stereo IPD adjustments, in meter (default IPD is 64mm).    
    case VK_OEM_PLUS:    
    case VK_INSERT:
        if (down)
            SConfig.SetIPD(SConfig.GetIPD() + 0.0005f * (ShiftDown ? 5.0f : 1.0f));
        break;
    case VK_OEM_MINUS:
    case VK_DELETE:
        if (down)
            SConfig.SetIPD(SConfig.GetIPD() - 0.0005f * (ShiftDown ? 5.0f : 1.0f));
        break;

    // Holding down Shift key accelerates adjustment velocity.
    case VK_SHIFT:
        ShiftDown = down;
        break;
    case VK_CONTROL:
        ControlDown = down;
        break;
    }
}


void OculusRoomTinyApp::OnIdle()
{
    double curtime = GetAppTime();
    float  dt      = float(curtime - LastUpdate);
    LastUpdate     = curtime;


    // Handle Sensor motion.
    // We extract Yaw, Pitch, Roll instead of directly using the orientation
    // to allow "additional" yaw manipulation with mouse/controller.
    if (pSensor)
    {        
        Quatf    hmdOrient = SFusion.GetOrientation();
        float    yaw = 0.0f;

        hmdOrient.GetEulerAngles<Axis_Y, Axis_X, Axis_Z>(&yaw, &EyePitch, &EyeRoll);

        EyeYaw += (yaw - LastSensorYaw);
        LastSensorYaw = yaw;    
    }    


    // Gamepad rotation.
    EyeYaw -= GamepadRotate.x * dt;

    if (!pSensor)
    {
        // Allow gamepad to look up/down, but only if there is no Rift sensor.
        EyePitch -= GamepadRotate.y * dt;

        const float maxPitch = ((3.1415f/2)*0.98f);
        if (EyePitch > maxPitch)
            EyePitch = maxPitch;
        if (EyePitch < -maxPitch)
            EyePitch = -maxPitch;
    }
    
    // Handle keyboard movement.
    // This translates EyePos based on Yaw vector direction and keys pressed.
    // Note that Pitch and Roll do not affect movement (they only affect view).
    if (MoveForward || MoveBack || MoveLeft || MoveRight)
    {
        Vector3f localMoveVector(0,0,0);
        Matrix4f yawRotate = Matrix4f::RotationY(EyeYaw);

        if (MoveForward)
            localMoveVector = ForwardVector;
        else if (MoveBack)
            localMoveVector = -ForwardVector;

        if (MoveRight)
            localMoveVector += RightVector;
        else if (MoveLeft)
            localMoveVector -= RightVector;

        // Normalize vector so we don't move faster diagonally.
        localMoveVector.Normalize();

        Vector3f orientationVector = yawRotate.Transform(localMoveVector);
        orientationVector *= MoveSpeed * dt * (ShiftDown ? 3.0f : 1.0f);

        EyePos += orientationVector;
    }

    else if (GamepadMove.LengthSq() > 0)
    {
        Matrix4f yawRotate = Matrix4f::RotationY(EyeYaw);
        Vector3f orientationVector = yawRotate.Transform(GamepadMove);
        orientationVector *= MoveSpeed * dt;
        EyePos += orientationVector;
    }

	// Update body
	Quatf d = Quatf(UpVector, EyeYaw-Mathf::Pi);
	body->SetOrientation(d);

	Vector3f bodyOrigin = EyePos;
	bodyOrigin.y -= 0.4;
	
	body->SetPosition(bodyOrigin);

    // Rotate and position View Camera, using YawPitchRoll in BodyFrame coordinates.
    // 
    Matrix4f rollPitchYaw = Matrix4f::RotationY(EyeYaw) * Matrix4f::RotationX(EyePitch) *
                            Matrix4f::RotationZ(EyeRoll);
    Vector3f up      = rollPitchYaw.Transform(UpVector);
    Vector3f forward = rollPitchYaw.Transform(ForwardVector);

    
    // Minimal head modelling.
    float headBaseToEyeHeight     = 0.15f;  // Vertical height of eye from base of head
    float headBaseToEyeProtrusion = 0.09f;  // Distance forward of eye from base of head

    Vector3f eyeCenterInHeadFrame(0.0f, headBaseToEyeHeight, -headBaseToEyeProtrusion);
    Vector3f shiftedEyePos = EyePos + rollPitchYaw.Transform(eyeCenterInHeadFrame);
    shiftedEyePos.y -= eyeCenterInHeadFrame.y; // Bring the head back down to original height

    View = Matrix4f::LookAtRH(shiftedEyePos, shiftedEyePos + forward, up); 

    // This is what transformation would be without head modeling.    
    // View = Matrix4f::LookAtRH(EyePos, EyePos + forward, up);    

    switch(SConfig.GetStereoMode())
    {
    case Stereo_None:
        Render(SConfig.GetEyeRenderParams(StereoEye_Center));
        break;

    case Stereo_LeftRight_Multipass:
        Render(SConfig.GetEyeRenderParams(StereoEye_Left));
        Render(SConfig.GetEyeRenderParams(StereoEye_Right));
        break;
    }
     
    pRender->Present();
    // Force GPU to flush the scene, resulting in the lowest possible latency.
    pRender->ForceFlushGPU();

	if (s_controller.isConnected()) {
		Leap::Frame frame = s_controller.frame();
		drawPointables(frame);
	}

	updatePhysics();

	if (s_controller.isConnected()) {
		Leap::Frame frame = s_controller.frame();
		processGestures(frame);
		checkButtons(frame);
	}
	
}


// Render the scene for one eye.
void OculusRoomTinyApp::Render(const StereoEyeParams& stereo)
{
    pRender->BeginScene(PostProcess);

    // Apply Viewport/Projection for the eye.
    pRender->ApplyStereoParams(stereo);    
    pRender->Clear();
    pRender->SetDepthMode(true, true);
	pRender->SetCamera(EyePos);
    
    Scene.Render(pRender, stereo.ViewAdjust * View);

    pRender->FinishScene();
}


//-------------------------------------------------------------------------------------
// ***** Win32-Specific Logic

bool OculusRoomTinyApp::setupWindow()
{

    WNDCLASS wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpszClassName = L"OVRAppWindow";
    wc.style         = CS_OWNDC;
    wc.lpfnWndProc   = systemWindowProc;
    wc.cbWndExtra    = sizeof(OculusRoomTinyApp*);
    RegisterClass(&wc);
   

    RECT winSize = { 0, 0, Width, Height };
    AdjustWindowRect(&winSize, WS_POPUP, false);
    hWnd = CreateWindowA("OVRAppWindow", "OculusRoomTiny", WS_POPUP|WS_VISIBLE,
                         HMDInfo.DesktopX, HMDInfo.DesktopY,
                         winSize.right-winSize.left, winSize.bottom-winSize.top,
                         NULL, NULL, hInstance, (LPVOID)this);


    // Initialize Window center in screen coordinates
    POINT center = { Width / 2, Height / 2 };
    ::ClientToScreen(hWnd, &center);
    WindowCenter = center;


    return (hWnd != NULL);
}

void OculusRoomTinyApp::destroyWindow()
{    
    pRender.Clear();

    if (hWnd)
    {
        // Release window resources.
        ::DestroyWindow(hWnd);
        UnregisterClass(L"OVRAppWindow", hInstance);
        hWnd = 0;
        Width = Height = 0; 
    }
}


LRESULT CALLBACK OculusRoomTinyApp::systemWindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE)
        pApp->hWnd = hwnd;
    return pApp->windowProc(msg, wp, lp);
}

void OculusRoomTinyApp::giveUsFocus(bool setFocus)
{
    if (setFocus)    
    {
        ::SetCursorPos(WindowCenter.x, WindowCenter.y);

        MouseCaptured = true;
        ::SetCapture(hWnd);
        ::ShowCursor(FALSE);

    }
    else
    {
        MouseCaptured = false;
        ::ReleaseCapture();
        ::ShowCursor(TRUE);
    }
}

LRESULT OculusRoomTinyApp::windowProc(UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_MOUSEMOVE:
        {
            if (MouseCaptured)
            {
                // Convert mouse motion to be relative (report the offset and re-center).
                POINT newPos = { LOWORD(lp), HIWORD(lp) };
                ::ClientToScreen(hWnd, &newPos);
                if ((newPos.x == WindowCenter.x) && (newPos.y == WindowCenter.y))
                    break;
                ::SetCursorPos(WindowCenter.x, WindowCenter.y);

                LONG dx = newPos.x - WindowCenter.x;
                LONG dy = newPos.y - WindowCenter.y;           
                pApp->OnMouseMove(dx, dy, 0);
            }
        }
        break;

    case WM_MOVE:
        {
            RECT r;
            GetClientRect(hWnd, &r);
            WindowCenter.x = r.right/2;
            WindowCenter.y = r.bottom/2;
            ::ClientToScreen(hWnd, &WindowCenter);
        }
        break;

    case WM_KEYDOWN:
        OnKey((unsigned)wp, true);
        break;
    case WM_KEYUP:
        OnKey((unsigned)wp, false);
        break;

    case WM_SETFOCUS:
        giveUsFocus(true);
        break;

    case WM_KILLFOCUS:
        giveUsFocus(false);
        break;

    case WM_CREATE:
        // Hack to position mouse in fullscreen window shortly after startup.
        SetTimer(hWnd, 0, 100, NULL);
        break;

    case WM_TIMER:
        KillTimer(hWnd, 0);
        giveUsFocus(true);
        break;

    case WM_QUIT:
    case WM_CLOSE:
        Quit = true;
        return 0;
    }

    return DefWindowProc(hWnd, msg, wp, lp);
}

static inline float GamepadStick(short in)
{
    float v;
    if (abs(in) < 9000)
        return 0;
    else if (in > 9000)
        v = (float) in - 9000;
    else
        v = (float) in + 9000;
    return v / (32767 - 9000);
}

static inline float GamepadTrigger(BYTE in)
{
    return (in < 30) ? 0.0f : (float(in-30) / 225);
}


int OculusRoomTinyApp::Run()
{
    // Loop processing messages until Quit flag is set,
    // rendering game scene inside of OnIdle().

    while (!Quit)
    {
        MSG msg;
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else
        {
            // Read game-pad.
            XINPUT_STATE xis;

            if (pXInputGetState && !pXInputGetState(0, &xis) &&
                (xis.dwPacketNumber != LastPadPacketNo))
            {
                OnGamepad(GamepadStick(xis.Gamepad.sThumbLX),
                          GamepadStick(xis.Gamepad.sThumbLY),
                          GamepadStick(xis.Gamepad.sThumbRX),
                          GamepadStick(xis.Gamepad.sThumbRY));
                //pad.LT = GamepadTrigger(xis.Gamepad.bLeftTrigger);
                LastPadPacketNo = xis.dwPacketNumber;
            }

            pApp->OnIdle();

            // Keep sleeping when we're minimized.
            if (IsIconic(hWnd))
                Sleep(10);
        }
    }

    return 0;
}


//-------------------------------------------------------------------------------------
// ***** Program Startup

int WINAPI WinMain(HINSTANCE hinst, HINSTANCE, LPSTR inArgs, int)
{
    int exitCode = 0;

    // Initializes LibOVR. This LogMask_All enables maximum logging.
    // Custom allocator can also be specified here.
    OVR::System::Init(OVR::Log::ConfigureDefaultLog(OVR::LogMask_All));

    // Scope to force application destructor before System::Destroy.
    {
        OculusRoomTinyApp app(hinst);
        //app.hInstance = hinst;

        exitCode = app.OnStartup(inArgs);
        if (!exitCode)
        {
            // Processes messages and calls OnIdle() to do rendering.
            exitCode = app.Run();
        }
    }

    // No OVR functions involving memory are allowed after this.
    OVR::System::Destroy();
  
    OVR_DEBUG_STATEMENT(_CrtDumpMemoryLeaks());
    return exitCode;
}

void OculusRoomTinyApp::checkButtons( Leap::Frame frame ) {
	int i = 0, j = 0;
	bool backPress = false;
	bool forwPress = false;
	Leap::Vector fb = Leap::Vector(forwardBtn->GetPosition().x,forwardBtn->GetPosition().y,forwardBtn->GetPosition().z);
	Leap::Vector bb = Leap::Vector(backWardBtn->GetPosition().x,backWardBtn->GetPosition().y,backWardBtn->GetPosition().z);

	for (i = 0; i < frame.hands().count(); i++) {
		Leap::Hand hand = frame.hands()[i];

		for (j = 0; j < hand.pointables().count(); j ++) {
			Leap::Vector fp = hand.pointables()[j].stabilizedTipPosition();
			Leap::Vector dif = fp - fb;
			if (dif.magnitude() < 0.02) {
				forwPress = true;
			}
			dif = fp - bb;
			if (dif.magnitude() < 0.02) {
				backPress = true;
			}
		}
	}

	if (forwPress && backPress)
	{
		backPress = false;
	}

	if (forwPress) {
		MoveForward = MoveForward | 1;
	}
	else {
		MoveForward = MoveForward & ~1; 
	}

	if (backPress) {
		MoveBack = MoveBack | 1;
	}
	else {
		MoveBack = MoveBack & ~1; 
	}
}

void OculusRoomTinyApp::processGestures( Leap::Frame frame ) {
	if (!gestureEnabled) {
		return;
	}

	TCHAR info[255];
	Leap::Hand currentHand1;
	Leap::Hand previousHand1;
	Leap::Hand currentHand2;
	Leap::Hand previousHand2;
	Vector3f v_o;
	Leap::Vector v_l;
	Leap::Vector v_l2;
	Leap::Vector v_l3;
	Leap::Vector v1;
	Leap::Vector v2;
	Leap::Vector v3;
	Leap::Vector v4;
	float m1;
	float m2;
	float m3;
	Quatf d;
	
	switch (currentGesture) {
	case IdleState:
		if (frame.hands().count() == 1) {
			currentGesture = OneHandState;
		}
		else if (frame.hands().count() == 2) {
			currentGesture = TwoHandsState;
		}
		break;
	case OneHandState:
		if (frame.hands().count() == 0) {
			currentGesture = IdleState;
			break;
		}
		else if (frame.hands().count() == 2) {
			currentGesture = TwoHandsState;
			break;
		}
		//Process a one handed gesture
		currentHand1 = frame.hands()[0];
		//v_l = currentHand.translation(m_lastFrame) * m_fGestureScale * m_fFrameScale;

		v1 = currentHand1.stabilizedPalmPosition();
		v2 = m_lastFrame.hands()[0].stabilizedPalmPosition();
		v_l = (v1-v2)*m_fFrameScale * m_fGestureScale;

		

		break;
	case TwoHandsState:
		if (frame.hands().count() == 0) {
			currentGesture = IdleState;
			break;
		}
		else if (frame.hands().count() == 1) {
			currentGesture = OneHandState;
			break;
		}
		//Process a two handed gesture

		//Translation
		v_l = frame.translation(m_lastFrame)*m_fFrameScale*m_fGestureScale;
		v_o = Vector3f(-v_l.x,v_l.y,-v_l.z);
		
		d = Quatf(UpVector, EyeYaw-Mathf::Pi);
		v_o = d.Rotate(v_o);

		teapot->SetPosition(teapot->GetPosition() + v_o);

		//Scale and rotation
		currentHand1 = frame.hands()[0];
		currentHand2 = frame.hands()[1];
		previousHand1 = m_lastFrame.hand(currentHand1.id());
		previousHand2 = m_lastFrame.hand(currentHand2.id());

		if (!currentHand1.isValid() || !currentHand2.isValid() || !previousHand1.isValid() || !previousHand2.isValid()) {
			break;
		}

		v1 = currentHand1.stabilizedPalmPosition();
		v2 = currentHand2.stabilizedPalmPosition();
		v3 = previousHand1.stabilizedPalmPosition();
		v4 = previousHand2.stabilizedPalmPosition();

		v_l = v1-v2;
		v_l2 = v3-v4;

		m1 = v_l.magnitude();
		m2 = v_l2.magnitude();

		m3 = (m1 - m2)*m_fFrameScale*10;

		teapot->SetScale(teapot->GetScale() + m3);

		//Rotation
		v_l = v_l.normalized();
		v_l2 = v_l2.normalized();
		
		m1 = v_l.roll();
		m2 = v_l2.roll();
		m3 = (m1-m2);

		if (m3 != 0) {
		swprintf(info, L"M1: %f, M2: %f, Rotation Z:%f\n", m1,m2,m3);
		OutputDebugStringW(info);
		}

		d = Quatf(UpVector, EyeYaw-Mathf::Pi);
		v_o = d.Rotate(ForwardVector);

		d = Quatf(v_o, m3*4);

		teapot->Rotate(d);
		break;

	default:
		break;
	}
}

void OculusRoomTinyApp::updatePhysics() {
	//Check every side
	if (EyePos.x - 0.3 < walls[0] || EyePos.x + 0.3 > walls[1]) {
		MoveBack = (MoveBack & ~1);
		MoveForward = (MoveBack & ~1);
		MoveLeft = (MoveLeft & ~1);
		MoveRight = (MoveRight & ~1);
		EyePos.x += EyePos.x > 0.0 ? -0.1 : 0.1;
	}
	if (EyePos.z - 0.3 < walls[3] || EyePos.z + 0.3 > walls[2]) {
		MoveBack = (MoveBack & ~1);
		MoveForward = (MoveBack & ~1);
		MoveLeft = (MoveLeft & ~1);
		MoveRight = (MoveRight & ~1);
		EyePos.z += EyePos.z > 0.0 ? -0.1 : 0.1;
	}
	if (EyePos.z > (walls[2] - 2.0)) {
		gestureEnabled = true;
	} else {
		gestureEnabled = false;
	}
}

void OculusRoomTinyApp::drawPointables( Leap::Frame frame )
{
	TCHAR info[255];

	const Leap::GestureList gestures = frame.gestures();
	for (int g = 0; g < gestures.count(); ++g) {
		Leap::Gesture gesture = gestures[g];
		switch (gesture.type()) {
			case Leap::Gesture::TYPE_CIRCLE: {
				Leap::CircleGesture circle = gesture;
				std::string clockwiseness;
				if (circle.pointable().direction().angleTo(circle.normal()) <= Leap::PI/4) {
				  clockwiseness = "clockwise";
				}
				else {
				  clockwiseness = "counterclockwise";
				}
				/*
				float sweptAngle = 0;
				if (circle.state() != Leap::Gesture::STATE_START) {
				  Leap::CircleGesture previousUpdate = Leap::CircleGesture(s_controller.frame(1).gesture(circle.id()));
				  sweptAngle = (circle.progress() - previousUpdate.progress()) * 2 * Leap::PI;
				}
				*/
				if ( clockwiseness == "counterclockwise" ) {
					MoveForward = (MoveForward & ~2);
				}
				MoveLeft = (MoveLeft & ~1);
				MoveRight = (MoveRight & ~1);
				break;
			}
			case Leap::Gesture::TYPE_SWIPE: {
				Leap::SwipeGesture swipe = gesture;
				if ( swipe.position().x > 0 ) {
					MoveRight = (MoveRight | 1);
				}
				else if ( swipe.position().x < 0 ) {
					MoveLeft = (MoveLeft | 1);
				}
				swprintf(info, L"Swipe:%f\n", swipe.position().x);
				OutputDebugStringW(info);
				break;
			}
			/*
			case Leap::Gesture::TYPE_KEY_TAP: {
				Leap::KeyTapGesture tap = gesture;
				swprintf(info, L"KeyTap:%f\n", tap.direction().y);
				OutputDebugStringW(info);
				break;
			}
			case Leap::Gesture::TYPE_SCREEN_TAP: {
				Leap::ScreenTapGesture screentap = gesture;
				if ( screentap.direction().y < 0 ) {
					MoveForward = (MoveForward | 2);
				}
				swprintf(info, L"ScreenTap:%f\n", screentap.direction().y);
				OutputDebugStringW(info);
				break;
			}*/
			default:
				std::cout << "Unknown gesture type." << std::endl;
				break;
		}
	}

	//Move hands
	if (frame.hands().count() != 0) {
		//remap hands if needed
		Leap::Hand leapHand;
		int handcount = frame.hands().count();
		
		leapLeftHand = frame.hand(leapLeftHand.id());
		leapRightHand = frame.hand(leapRightHand.id());

		if (!leapLeftHand.isValid() && !leapRightHand.isValid() && handcount == 1) {
			//Assign valid hand to righthand
			leapRightHand = frame.hands()[0];
		} 
		else if (!leapLeftHand.isValid() && !leapRightHand.isValid() && handcount == 2) {
			//Remap
			leapLeftHand = frame.hands().leftmost();

			if (leapLeftHand.id() == frame.hands()[0].id()) {
				leapRightHand = frame.hands()[1];
			} else {
				leapRightHand = frame.hands()[0];
			}
		}
		else if (leapLeftHand.isValid() && !leapRightHand.isValid() && handcount == 2) {
			if (leapLeftHand.id() == frame.hands()[0].id()) {
				leapRightHand = frame.hands()[1];
			} else {
				leapRightHand = frame.hands()[0];
			}
		}
		else if (!leapLeftHand.isValid() && leapRightHand.isValid() && handcount == 2) {
			if (leapRightHand.id() == frame.hands()[0].id()) {
				leapLeftHand = frame.hands()[1];
			} else {
				leapLeftHand = frame.hands()[0];
			}
		}

		Node * handNode;
		for (int x = 0; x < 2; x++)
		{
			if (x == 0) {
				leapHand = leapLeftHand;
				handNode = leftHand;
			}
			else {
				leapHand = leapRightHand;
				handNode = rightHand;
			}

			if (leapHand.isValid()) {
				Node *modeln = (((Container*)handNode)->Nodes[0]);
				Model *model = (Model *) modeln;
				model->Visible = true;
				
				if (leapHand.translationProbability(m_lastFrame) > TRANSLATION_LIMIT) {
					Leap::Vector np = leapHand.stabilizedPalmPosition() * m_fFrameScale;
					handNode->SetPosition(Vector3f(-np.x, np.y, -np.z));
					
				}

				//swprintf(info, L"Sphere:%f\n", leapHand.sphereRadius());
				//OutputDebugStringW(info);

				//Fingers
				Leap::Vector handXBasis =  leapHand.palmNormal().cross(leapHand.direction()).normalized();
				Leap::Vector handYBasis = -leapHand.palmNormal();
				Leap::Vector handZBasis = -leapHand.direction();
				Leap::Vector handOrigin =  leapHand.palmPosition();
				Leap::Matrix handTransform = Leap::Matrix(handXBasis, handYBasis, handZBasis, handOrigin);
				handTransform = handTransform.rigidInverse();

				for( int f = 0; f < leapHand.fingers().count(); f++ ) {
					Node *finger = (((Container*)handNode)->Nodes[f+1]);
					Model *fingerModel = (Model *) finger;
					fingerModel->Visible = true;
					Leap::Finger leapFinger = leapHand.fingers()[f];
					Leap::Vector transformedPosition = handTransform.transformPoint(leapFinger.stabilizedTipPosition()) * m_fFrameScale;
					finger->SetPosition(Vector3f(-transformedPosition.x,transformedPosition.y,-transformedPosition.z));
				}

				for (int f = leapHand.fingers().count(); f < 5; f++) {
					Node *finger = (((Container*)handNode)->Nodes[f+1]);
					Model *fingerModel = (Model *) finger;
					fingerModel->Visible = false;
				}

				
			}
			else {
				for( int f = 0; f < 6; f++ ) {
					Node *modeln = (((Container*)handNode)->Nodes[f]);
					Model *model = (Model *) modeln;
					model->Visible = false;
				}
			}
		}
	} else {
		for( int f = 0; f < 6; f++ ) {
			Node *modeln = (((Container*)leftHand)->Nodes[f]);
			Model *model = (Model *) modeln;
			model->Visible = false;
		}
		for( int f = 0; f < 6; f++ ) {
			Node *modeln = (((Container*)rightHand)->Nodes[f]);
			Model *model = (Model *) modeln;
			model->Visible = false;
		}
	}
	m_lastFrame = frame;
}
