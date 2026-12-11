#include <GLFW/glfw3.h>
#include <GL/glu.h>
#include <iostream>
#include <cmath>
#include <vector>

#include "objects.hpp"


int main(int argc, char** argv) {

    if (!glfwInit()) {
        return 1; // error - GLFW init failed
    }

    // to select these, I need to do glfwMakeContextCurrent(window_name)
    GLFWwindow* affine_window = glfwCreateWindow(800, 800, "Affine Space", NULL, NULL);
    GLFWwindow* projective_window = glfwCreateWindow(500, 500, "Projective Space", NULL, NULL);

    // set up affine window
    glfwMakeContextCurrent(affine_window);
    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);

    // camera state
    BidirectionController yaw_state(30, GLFW_KEY_D, GLFW_KEY_A, 30.0, affine_window);
    BidirectionController pitch_state(0, GLFW_KEY_S, GLFW_KEY_W, 30.0, affine_window);
    BidirectionController zoom_state(10, GLFW_KEY_E, GLFW_KEY_Q, 8.0, affine_window);
    TimeStateMachine affine_time;

    // colors
    HexColor conic_color(168, 50, 50);
    HexColor plane_color(50, 104, 168);
    HexColor intersect_color(133, 50, 168);

    // projective plane state
    RotatablePlane plane(affine_window, 30.0, GLFW_KEY_U, GLFW_KEY_J, GLFW_KEY_O, GLFW_KEY_L, 2.0, GLFW_KEY_I, GLFW_KEY_K, HexColor(74, 167, 207), 5.0);

    // conic
    Conic conic(4.0f, 4.0f, conic_color);

    // runs every frame?
    while (!glfwWindowShouldClose(affine_window)) // needs to include both windows at some point
    {
        // ----- ----- start by sketching affine space
        glfwMakeContextCurrent(affine_window);

        // update time/yaw
        float delta_t = affine_time.get_delta();
        float yaw = yaw_state.get(delta_t);
        float pitch = pitch_state.get(delta_t);

        // update camera distance
        float dist = zoom_state.get(delta_t);
        if (dist < 2.0f)  dist = 2.0f;     // min
        if (dist > 40.0f) dist = 40.0f;    // max

        // update plane
        plane.update(delta_t);

        // ---- set up affine window
        int w, h;
        glfwGetFramebufferSize(affine_window, &w, &h); // get window size
        glViewport(0, 0, w, h); // say were drawing to whole window
        glClearColor(0.1f, 0.1f, 0.13f, 1.0f); // set screen to gray, easier to see
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // clear screen

        // set up projection stack
        glMatrixMode(GL_PROJECTION); // necessary for setup?
        glLoadIdentity(); // set perspective matrix to identity matrix
        // set 45 fov, w/h aspect ratio, 0.1 camera distance to be clipped, 100 distance to be hidden
        gluPerspective(45.0, (float)w / h, 0.1, 100.0); 

        // set up object stack - camera
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity(); // load identity matrix
        gluLookAt(
            dist * std::cos(to_rad(pitch)) * std::sin(to_rad(yaw)), // calculate x position on viewing circle                
            dist * std::sin(to_rad(pitch)), // calculate y position on viewing circle              
            dist * std::cos(to_rad(pitch)) * std::cos(to_rad(yaw)), // calculate z position on viewing circle               
            0, 0, 0, // look at origin
            0, 1, 0); // define up vector
        
        // ---- draw objects
        conic.draw();
        plane.draw();
        // ---- 

        // ---- draw conic and plane intersections
        std::vector<glm::vec2> local_intersection_coords = plane.get_local_intersection(&conic);
        draw_curve(
            map_local_to_world(local_intersection_coords, plane.get_local_to_world_matrix()),
            intersect_color,
            4.0f
        );
        // ----

        // // ---- make coordinate axis
        // glLineWidth(3.0f); // set width of axis lines
        // glBegin(GL_LINES); // define verticies to form line segments
        //     // x axis, set color to red
        //     glColor3f(1, 0, 0); glVertex3f(-3, 0, 0); glVertex3f(3, 0, 0);
        //     // y axis, set color to green
        //     glColor3f(0, 1, 0); glVertex3f(0, -4, 0); glVertex3f(0, 4, 0);
        //     // z axis, set color to blue
        //     glColor3f(0, 0, 1); glVertex3f(0, 0, -3); glVertex3f(0, 0, 3);
        // glEnd(); // end defining objects
        // // ----

        glfwSwapBuffers(affine_window); // send buffer we just updated to the renderer

        // ---- ---- projective window ---- ----

        // ---- set up
        glfwMakeContextCurrent(projective_window);

        // use w,h from before
        glfwGetFramebufferSize(projective_window, &w, &h); // get window size
        glViewport(0, 0, w, h); // say were drawing to whole window
        glClearColor(0.1f, 0.1f, 0.13f, 1.0f); // set screen to gray, easier to see
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // clear screen

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        float size = plane.get_size();
        glOrtho(-size, size, -size, size, -1, 1);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // ---- draw points
        glPointSize(2.0f);
        glColor3f(intersect_color.get_r(), intersect_color.get_g(), intersect_color.get_b());
        glBegin(GL_POINTS);
            for (const glm::vec2& p : local_intersection_coords) glVertex2f(p.x, p.y);
        glEnd();

        glfwSwapBuffers(projective_window);
        // ---- ---- end ---- ----

        glfwPollEvents(); // read keyboard events  

    }

    glfwTerminate();

    return 0;
}