#include "simulator/gui.h"
#include "simulator/sim_step.h"
#include "simulator/sim_state.h"
#include "wrappers/sdl_context.h"
#include "wrappers/sdl_imgui.h"
#include "wrappers/sdl_imgui_context.h"
#include <glad/glad.h>
#include <implot.h>
#include <iostream>

using namespace biro;

int main(int argc, char* argv[]) {
    SimState state;
    init_sim_state(&state);

    CoggingMapRequest cogging_request;

    VizData viz_data;
    init_viz_data(&viz_data);

    VizOptions viz_options;

    wrappers::SdlContext sdl_context("Biro Motor Simulator",
                                     /*width=*/1920 / 2,
                                     /*height=*/1080 / 2);

    if (sdl_context.status_ != 0) {
        return -1;
    }

    if (gladLoadGL() == 0) {
        printf("Failed to initialize OpenGL loader!\n");
        exit(-1);
    }

    wrappers::SdlImguiContext imgui_context(sdl_context.window_,
                                            sdl_context.gl_context_);

    // sync once so the initial motor/board/foc state matches the default config
    // (also derives the FOC PI gains from the default motor params)
    sync_config_to_state(&state, &cogging_request);

    bool quit_flag = false;
    while (!quit_flag) {
        quit_flag = wrappers::process_sdl_imgui_events(sdl_context.window_);
        if (quit_flag) {
            break;
        }

        wrappers::sdl_imgui_newframe(sdl_context.window_);

        if (!state.config.paused) {
            update_rolling_buffers(state.time, state.board, state.motor,
                                   state.foc, &viz_data.rolling_buffers);
        }
        run_gui(viz_data, &viz_options, state, &state.config,
                &cogging_request);

        if (!state.config.paused) {
            sync_config_to_state(&state, &cogging_request);
            step_simulation_frame(&state);
        }

        ImGui::Render();
        int display_w, display_h;
        SDL_GetWindowSize(sdl_context.window_, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.0, 0.0, 0.0, 0.0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(sdl_context.window_);
    }

    return 0;
}
