#include "Includes.h"
#include "SimCFG.h"
#include "Vectors.h"
#include "CustomImGUIHelpers.h"
#include "Analysis.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
	HWND window,
	UINT message,
	WPARAM wideParameter,
	LPARAM longParameter
);

long __stdcall WindowProcess(
	HWND window,
	UINT message,
	WPARAM wideParameter,
	LPARAM longParameter)
{
	if (ImGui_ImplWin32_WndProcHandler(window, message, wideParameter, longParameter))
		return true;

	switch (message)
	{
	case WM_SIZE: {
		if (GUI::device && wideParameter != SIZE_MINIMIZED)
		{
			GUI::presentParameters.BackBufferWidth = LOWORD(longParameter);
			GUI::presentParameters.BackBufferHeight = HIWORD(longParameter);
			GUI::ResetDevice();
		}
	}return 0;

	case WM_SYSCOMMAND: {
		if ((wideParameter & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
			return 0;
	}break;

	case WM_DESTROY: {
		PostQuitMessage(0);
	}return 0;

	case WM_LBUTTONDOWN: {
		GUI::position = MAKEPOINTS(longParameter); // set click points
	}return 0;

	case WM_MOUSEMOVE: {
		if (wideParameter == MK_LBUTTON)
		{
			const auto points = MAKEPOINTS(longParameter);
			auto rect = ::RECT{ };

			GetWindowRect(GUI::window, &rect);

			rect.left += points.x - GUI::position.x;
			rect.top += points.y - GUI::position.y;

			if (GUI::position.x >= 0 &&
				GUI::position.x <= GUI::WIDTH &&
				GUI::position.y >= 0 && GUI::position.y <= 19)
				SetWindowPos(
					GUI::window,
					HWND_TOPMOST,
					rect.left,
					rect.top,
					0, 0,
					SWP_SHOWWINDOW | SWP_NOSIZE | SWP_NOZORDER
				);
		}

	}return 0;

	}

	return DefWindowProc(window, message, wideParameter, longParameter);
}

void GUI::CreateHWindow(const char* windowName) noexcept
{
	windowClass.cbSize = sizeof(WNDCLASSEX);
	windowClass.style = CS_CLASSDC;
	windowClass.lpfnWndProc = WindowProcess;
	windowClass.cbClsExtra = 0;
	windowClass.cbWndExtra = 0;
	windowClass.hInstance = GetModuleHandleA(0);
	windowClass.hIcon = 0;
	windowClass.hCursor = 0;
	windowClass.hbrBackground = 0;
	windowClass.lpszMenuName = 0;
	windowClass.lpszClassName = "class001";
	windowClass.hIconSm = 0;

	RegisterClassEx(&windowClass);

	window = CreateWindowEx(
		0,
		"class001",
		windowName,
		WS_POPUP,
		100,
		100,
		WIDTH,
		HEIGHT,
		0,
		0,
		windowClass.hInstance,
		0
	);

	ShowWindow(window, SW_SHOWDEFAULT);
	UpdateWindow(window);
}

void GUI::DestroyHWindow() noexcept
{
	DestroyWindow(window);
	UnregisterClass(windowClass.lpszClassName, windowClass.hInstance);
}

bool GUI::CreateDevice() noexcept
{
	d3d = Direct3DCreate9(D3D_SDK_VERSION);

	if (!d3d)
		return false;

	ZeroMemory(&presentParameters, sizeof(presentParameters));

	presentParameters.Windowed = TRUE;
	presentParameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
	presentParameters.BackBufferFormat = D3DFMT_UNKNOWN;
	presentParameters.EnableAutoDepthStencil = TRUE;
	presentParameters.AutoDepthStencilFormat = D3DFMT_D16;
	presentParameters.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

	if (d3d->CreateDevice(
		D3DADAPTER_DEFAULT,
		D3DDEVTYPE_HAL,
		window,
		D3DCREATE_HARDWARE_VERTEXPROCESSING,
		&presentParameters,
		&device) < 0)
		return false;

	return true;
}

void GUI::ResetDevice() noexcept
{
	ImGui_ImplDX9_InvalidateDeviceObjects();

	const auto result = device->Reset(&presentParameters);

	if (result == D3DERR_INVALIDCALL)
		IM_ASSERT(0);

	ImGui_ImplDX9_CreateDeviceObjects();
}

void GUI::DestroyDevice() noexcept
{
	if (device)
	{
		device->Release();
		device = nullptr;
	}

	if (d3d)
	{
		d3d->Release();
		d3d = nullptr;
	}
}

void GUI::CreateImGui() noexcept
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ::ImGui::GetIO();

	io.IniFilename = NULL;

	ImGui::StyleColorsDark();

	ImGui_ImplWin32_Init(window);
	ImGui_ImplDX9_Init(device);
}

void GUI::DestroyImGui() noexcept
{
	ImGui_ImplDX9_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
}

void GUI::BeginRender() noexcept
{
	MSG message;
	while (PeekMessage(&message, 0, 0, 0, PM_REMOVE))
	{
		TranslateMessage(&message);
		DispatchMessage(&message);

		if (message.message == WM_QUIT)
		{
			isRunning = !isRunning;
			return;
		}
	}

	// Start the Dear ImGui frame
	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
}

void GUI::EndRender() noexcept
{
	ImGui::EndFrame();

	device->SetRenderState(D3DRS_ZENABLE, FALSE);
	device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);

	device->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_RGBA(0, 0, 0, 255), 1.0f, 0);

	if (device->BeginScene() >= 0)
	{
		ImGui::Render();
		ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
		device->EndScene();
	}

	const auto result = device->Present(0, 0, 0, 0);

	// Handle loss of D3D9 device
	if (result == D3DERR_DEVICELOST && device->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
		ResetDevice();
}


/*

ABOVE THIS IS ALL BOILERPLATE AND I DID NOT WRITE IT

*/

void GUI::Render() noexcept
{
	ImGui::SetNextWindowPos({ 0, 0 });
	ImGui::SetNextWindowSize({ WIDTH, HEIGHT });
	ImGui::Begin("VectorSIM", &isRunning, ImGuiWindowFlags_AlwaysAutoResize);
	applyStyle();

	// Field Equation
	ImGui::Text("Input Field Equation");
	static char equationBuffer1[64] = "";
	static char equationBuffer2[64] = "";
	CustomInputText("P(x, y)", equationBuffer1, sizeof(equationBuffer1));
	CustomInputText("Q(x, y)", equationBuffer2, sizeof(equationBuffer2));
	ImGui::InputDouble("Grid Size X", &Config::gridSizeX, 0.5, 1.0, "%.2f");
	ImGui::InputDouble("Grid Size Y", &Config::gridSizeY, 0.5, 1.0, "%.2f");
	CustomCheckbox("Show Grid", &Config::showGrid);

	if (CustomButton("Apply New Vector Field")) {
		bool valid = vectorField.updateExpressions(equationBuffer1, equationBuffer2);
		if (valid) {
			vectorField.generateField(-1 * Config::gridSizeX / 2, Config::gridSizeX / 2, -1 * Config::gridSizeY / 2, Config::gridSizeY / 2);
		}
		else {
			MessageBoxA(0, "Invalid field equations", "Error", MB_ICONERROR);
		}
	}

	ImGui::Separator();
	ImGui::Text("Numerical Analysis Settings");
	ImGui::SliderFloat("Derivative Step (h)", reinterpret_cast<float*>(&Config::stepSizeH), 0.00001f, 0.1f, "%.5f");

	ImGui::Text("Conservative: %s", vectorField.isConservative(Config::stepSizeH) ? "Yes" : "No");
	ImGui::Text("Curl: <%.2f, %.2f, %.2f>", std::get<0>(vectorField.m_curl), std::get<1>(vectorField.m_curl), std::get<2>(vectorField.m_curl));

	ImGui::Separator();
	ImGui::Text("Kinematics");
	CustomCheckbox("Enable Physics Step", &Config::enableParticles);
	ImGui::SliderFloat("Time Step (dt)", reinterpret_cast<float*>(&Config::timeStep), 0.001f, 0.100f, "%.3f");
	const char* solvers[] = { "Euler", "Midpoint", "Runge-Kutta 4" };
	ImGui::Combo("Solver", &Config::solverType, solvers, IM_ARRAYSIZE(solvers));
	CustomCheckbox("Show Trajectory Trails", &Config::showTrails);
	if (Config::showTrails) {
		ImGui::SliderInt("Trail Length", &Config::trailLength, 5, 200);
	}
	CustomCheckbox("Continuous Flow Mode", &Config::continuousFlow);
	if (CustomButton("Clear All Particles")) {
		vectorField.m_particles.clear();
	}

	ImGui::Separator();
	ImGui::Text("Pathing & Line Integration");
	// Switch between manual drawing and math equations
	ImGui::RadioButton("Freehand Path (Click on grid)", Config::autoParameterize == false);
	if (ImGui::IsItemClicked()) Config::autoParameterize = false;
	ImGui::SameLine();
	ImGui::RadioButton("Auto Parameterization", Config::autoParameterize == true);
	if (ImGui::IsItemClicked()) Config::autoParameterize = true;


	if (!Config::autoParameterize) {
		// UI Instruction for freehand drawing
		ImGui::TextColored(ImVec4(1.0f, 0.0f, 1.0f, 1.0f), "[Left-Click] on the grid to plot path vertices.");
	}

	static char paramX[64] = "cos(t)";
	static char paramY[64] = "sin(t)";
	if (Config::autoParameterize) {
		CustomInputText("x(t)", paramX, sizeof(paramX));
		CustomInputText("y(t)", paramY, sizeof(paramY));
		ImGui::InputDouble("t Start", &Config::paramTStart, 0.1, 1.0, "%.2f");
		ImGui::InputDouble("t End", &Config::paramTEnd, 0.1, 1.0, "%.2f");
		ImGui::InputDouble("t Step", &Config::paramStep, 0.01, 0.1, "%.3f");

		if (CustomButton("Generate Parametric Path")) {
			if (vectorField.updatePathExpressions(paramX, paramY)) {
				Config::integrationPath = vectorField.generateParameterizedPath(Config::paramTStart, Config::paramTEnd, Config::paramStep);
				Config::currentLineIntegral = vectorField.computeLineIntegral(Config::integrationPath);
			}
			else {
				MessageBoxA(0, "Invalid parametric equations", "Error", MB_ICONERROR);
			}
		}
	}

	ImGui::Text("Work Done on Particle Over Path: %.5f", Config::currentLineIntegral);
	if (CustomButton("Clear Path")) {
		Config::integrationPath.clear();
		Config::currentLineIntegral = 0.0;
	}

	ImGui::Separator();
	if (CustomButton("Save Config")) {
		AnalysisSaver::writeSummary(Config::gridSizeX, Config::gridSizeY, vectorField.m_curl, vectorField.isConservative(Config::stepSizeH), equationBuffer1, equationBuffer2);
	}
	ImGui::SameLine();
	if (CustomButton("Load Latest Config")) {
		std::vector<std::string> fields = AnalysisSaver::loadLatestField();
		if (!fields.empty()) {
			bool valid = vectorField.updateExpressions(fields[0], fields[1]);
			if (valid) {
				vectorField.generateField(-1 * Config::gridSizeX / 2, Config::gridSizeX / 2, -1 * Config::gridSizeY / 2, Config::gridSizeY / 2);
				strncpy_s(equationBuffer1, fields[0].c_str(), sizeof(equationBuffer1));
				strncpy_s(equationBuffer2, fields[1].c_str(), sizeof(equationBuffer2));
			}
			else {
				MessageBoxA(0, "Failed to parse loaded equations", "Error", MB_ICONERROR);
			}
		}
	}
	ImGui::End();
}






