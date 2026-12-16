// Exercise the Windows SDL input path from a cold start in Settings.
// Included by input_sdl_test.cpp for its overlay and host stubs.
static int controller_gyro_test() {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS));
    input::init();
    auto mapping = input_map::Mapping::defaults();
    mapping.background_controllers = true;
    input_map::set_current(mapping, false);
    auto* tv = SDL_CreateWindow("TV", 32, 32, SDL_WINDOW_HIDDEN);
    assert(tv);
    input::set_prompt_window(tv);
    auto poll = [] {
        SDL_UpdateJoysticks();
        for (SDL_Event e; SDL_PollEvent(&e);) input::handle_event(e);
        input::update();
    };
    SDL_VirtualJoystickSensorDesc sensors[] = {{SDL_SENSOR_GYRO, 250.f}, {SDL_SENSOR_ACCEL, 250.f}};
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.name = "Steam Controller";
    desc.vendor_id = 0x28DE;
    desc.product_id = 0x1304;
    desc.nsensors = 2;
    desc.sensors = sensors;
    static bool enabled = false;
    desc.SetSensorsEnabled = [](void*, bool on) { enabled = on; return true; };
    const auto id = SDL_AttachVirtualJoystick(&desc);
    assert(id);
    poll();
    auto* pad = SDL_OpenJoystick(id);
    assert(pad && !enabled && motion::gyro_controllers() == 1);
    overlayOpen = true;
    motion::set_settings(motion::from_saved({{"gyro.format","2"},{"gyro.source","controller"}}));
    poll();
    assert(enabled);
    Uint64 t = 1000000;
    auto samples = [&](int count, float yaw) {
        const float accel[] = {0, 9.81f, 0}, gyro[] = {0, yaw, 0};
        for (int i = 0; i < count; ++i, t += 4000000) {
            assert(SDL_SendJoystickVirtualSensorData(pad, SDL_SENSOR_ACCEL, t, accel, 3));
            assert(SDL_SendJoystickVirtualSensorData(pad, SDL_SENSOR_GYRO, t, gyro, 3));
            poll();
        }
    };
    const auto before = motion::vpad(false);
    samples(150, 0);
    samples(50, 1);
    const auto status = motion::status();
    printf("Controller in Settings: %s\n", status.c_str());
    assert(status.find("Receiving motion") != std::string::npos);
    overlayOpen = false;
    poll();
    const auto after = motion::vpad(false);
    assert(std::abs(before.dir[0].x - after.dir[0].x) < 0.00001f);
    samples(150, 0);
    samples(50, 1);
    const auto moved = motion::vpad(false);
    assert(std::abs(after.dir[0].x - moved.dir[0].x) > 0.001f);
    motion::set_settings({});
    poll();
    assert(!enabled);
    SDL_CloseJoystick(pad);
    SDL_DetachVirtualJoystick(id);
    poll();
    assert(motion::gyro_controllers() == 0);
    input::set_prompt_window(nullptr);
    SDL_DestroyWindow(tv);
    SDL_Quit();
    puts("Controller gyro sensor reporting, menu isolation and gameplay motion passed");
    return 0;
}
