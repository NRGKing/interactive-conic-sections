#ifndef OBJECTS_H
#define OBJECTS_H

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>

// ---- HELPER FUNCTIONS ----

// has to be float, double doesnt let me pass it to glm
float to_rad(float deg) {
    return deg * (M_PI) / 180.0;
}

float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

// ---- CLASSES ----

struct HexColor {
    int re, gr, bl;

    HexColor(int red, int green, int blue) : re(red), gr(green), bl(blue) {};
    HexColor(const HexColor &c) : re(c.re), gr(c.gr), bl(c.bl) {};

    float get_r() {return re / 255.0f;}
    float get_g() {return gr / 255.0f;}
    float get_b() {return bl / 255.0f;}
};

struct TimeStateMachine {

    float last_time;

    TimeStateMachine() : last_time(glfwGetTime()) {};

    // returns delta_t
    float get_delta() {
        float ret = glfwGetTime() - last_time;
        last_time = glfwGetTime();

        return ret;
    }

};

struct MonodirectionController {

    GLFWwindow* window;

    float speed; float val;
    int key; int dir;

    MonodirectionController(float start, int key, int dir, float speed, GLFWwindow* window) 
        : window(window), speed(speed), val(start), key(key), dir(dir) {}
    
    float get(float dt) {
        if (dir > 0) {
            if (glfwGetKey(window, key) == GLFW_PRESS) this->val += speed * dt;
        }
        else {
            if (glfwGetKey(window, key) == GLFW_PRESS) this->val -= speed * dt;
        }

        return val;
    }


};

struct BidirectionController {

    GLFWwindow* window;

    float speed;
    float val;
    int up, down;

    BidirectionController(float start, int up_key, int down_key, float speed, GLFWwindow* window) 
        : window(window), speed(speed), val(start), up(up_key), down(down_key) {}

    // returns new val
    float get(float dt) {
        if (glfwGetKey(window, up) == GLFW_PRESS) this->val += speed * dt;
        if (glfwGetKey(window, down) == GLFW_PRESS) this->val -= speed * dt;

        return val;
    }

};

// needed so plane can access conic
class Conic;

class RotatablePlane {

    private:
        BidirectionController pitch, roll, y;
        HexColor color;
        float size;
    
    public:
        RotatablePlane(GLFWwindow* window, float rot_speed, int pitch_up_key, int pitch_down_key, int roll_up_key, 
            int roll_down_key, float up_speed, int up_key, int down_key, HexColor color, float size) :

            pitch(0, pitch_up_key, pitch_down_key, rot_speed, window),
            roll(0, roll_up_key, roll_down_key, rot_speed, window),
            y(0, up_key, down_key, up_speed, window),
            color(color),
            size(size)
        {}
        
        void update(float dt) {
            y.get(dt);
            pitch.get(dt);
            roll.get(dt);

            if (glfwGetKey(roll.window, GLFW_KEY_1) == GLFW_PRESS) {roll.val = 45.0; pitch.val = 0; y.val = 0;}
            else if (glfwGetKey(roll.window, GLFW_KEY_2) == GLFW_PRESS) {roll.val = 30.0; pitch.val = 0; y.val = 0;}
            else if (glfwGetKey(roll.window, GLFW_KEY_3) == GLFW_PRESS) {roll.val = 60.0; pitch.val = 0; y.val = 0;}
            else if (glfwGetKey(roll.window, GLFW_KEY_4) == GLFW_PRESS) {roll.val = 90.0; pitch.val = 0; y.val = 0;}

            else if (glfwGetKey(roll.window, GLFW_KEY_0) == GLFW_PRESS) {roll.val = 0.0; pitch.val = 0; y.val = 0;} // reset
        }

        float get_size() {
            return size;
        }

        float get_y(float dt) {return y.get(0);}
        float get_pitch(float dt) {return pitch.get(0);}
        float get_roll(float dt) {return roll.get(0);}

        glm::mat4 get_matrix() {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(0.0f, y.get(0), 0.0f)); // move up y units
            model = glm::rotate(model, glm::radians(roll.get(0)),  glm::vec3(1, 0, 0)); // rotate by roll in x axis
            model = glm::rotate(model, glm::radians(pitch.get(0)),  glm::vec3(0, 0, 1)); // rotate by pitch on z axis
            return model;
        }

        glm::mat3x4 get_local_to_world_matrix() {
            glm::mat4 model = this->get_matrix();

            return glm::mat3x4(model[0], model[2], model[3]);
        }

        void draw() {

            // create matrix
            glm::mat4 model = this->get_matrix();

            // translate current origin by matrix
            glMatrixMode(GL_MODELVIEW);
            glPushMatrix();
            glMultMatrixf(glm::value_ptr(model)); 

            // set it to wireframe
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

            // draw plane
            glBegin(GL_QUADS);
                glColor3f(color.get_r(), color.get_g(), color.get_b());
                glNormal3f(0.0f, 1.0f, 0.0f);
                
                glVertex3f(-size, 0.0f, -size);
                glVertex3f(-size, 0.0f,  size);
                glVertex3f( size, 0.0f,  size);
                glVertex3f( size, 0.0f, -size);
            glEnd();

            // undo changes to origin
            glPopMatrix(); 
        }

        // returns local coordinates (u, w) for the conic c
        std::vector<glm::vec2> get_local_intersection(Conic *cone);
};

class Conic {
    private:
        // conic is centered at 0,0
        float radius, height;
        float scale = 1;
        HexColor color;
    
    public:

        Conic(float radius, float height, HexColor color) : radius(radius), height(height), color(color) {};

        float max_y() {
            return scale * height;
        }

        float get_k() {
            return radius / height;
        }

        void draw() {

            GLUquadric* quad = gluNewQuadric();
            gluQuadricDrawStyle(quad, GLU_SILHOUETTE); 

            glPushMatrix();
                glTranslatef(0.0f, 0.0f, 0.0f);            // where the center of the base goes
                glRotatef(-90.0f, 1, 0, 0);                // tip points up (+Y) instead of toward +Z

                glColor3f(color.get_r(), color.get_g(), color.get_b());

                gluCylinder(quad, 0.0, radius * scale, height * scale, 32, 32);  // base radius r, top radius 0 = a point

                glRotatef(180.0f, 1, 0, 0);                
                gluCylinder(quad, 0.0, radius * scale, height * scale, 32, 32);

            glPopMatrix();

            gluDeleteQuadric(quad);
        }

        glm::mat4 get_matrix() { // get the matrix such that for X (homogenous coord point) X^T * Q * X = 0 if X lies on the cone surface
            float k = get_k();

            glm::mat4 Q(0.0f);
            Q[0][0] =  1.0f;
            Q[1][1] = -k * k;
            Q[2][2] =  1.0f;

            return Q;
        }

        // get the matrix of the conic restricted to plane p
        // so it will return the matrix where Mx = 0 gives x that describes the curve
        glm::mat3 restrict_matrix(RotatablePlane *p) { 
            
            glm::mat3x4 T = p->get_local_to_world_matrix();

            return glm::transpose(T) * this->get_matrix() * T;
        }

};

// define after conic so it can use conic functions
// returns local coordinates (u, w) for the conic c
std::vector<glm::vec2> RotatablePlane::get_local_intersection(Conic *cone) {
    // save out vector
    std::vector<glm::vec2> out;

    // get conic matrix restricted to plane
    glm::mat3 C = cone->restrict_matrix(this);

    // get plane local -> global matrix
    glm::mat4 M = this->get_matrix();

    // bounds check to push to out
    auto bounds_check_push = [&](float u, float w) {
        if (fabsf(u) > size || fabsf(w) > size) return; // past plane bounds - ideal point ish

        // convert to global
        glm::vec3 P = glm::vec3(M * glm::vec4(u, 0.0f, w, 1.0f));

        // dont need?
        // // make sure point isnt past drawn conic - ideal point ish
        // if (fabsf(P.y) <= cone->max_y()) out.emplace_back(u, w);
        out.emplace_back(u, w);
    };


    const int samples = 250;

    for (int run = 0; run <= 1; run++) {

        // index of variables
        int solve_for = 0; int sweep = 1;
        if (run == 1) { // 2nd run
            solve_for = 1; sweep = 0;
        }

        for (int i = 0; i <= samples; i++) {

            // sweep t
            float t = lerp(-size, size, ((float)i) / ((float)samples));

            // allows us to easily push to out
            auto push_out = [&](float x) {
                if (run == 0) bounds_check_push(x, t);
                else           bounds_check_push(t, x);
            };

            // this is our p, also save C * p
            glm::vec3 p0(0.0f, 0.0f, 1.0f); p0[sweep] = t;
            glm::vec3 C_p0 = C * p0;

            // find quadratic (will be ax^2 + bx + c)
            float a = C[solve_for][solve_for];
            float b = 2.0f * C_p0[solve_for];
            float c = glm::dot(p0, C_p0);

            // check linear and solve
            if (fabsf(a) < 1e-6) { // no x^2 term
                if (fabsf(b) > 1e-6f) // make sure x term exists
                    push_out(-c / b);
            }
            // solve quadratic
            else {
                float discrim = b * b - 4.0f * a * c; // discriminant of quadratic

                // negative discriminant means no solutions
                if (discrim < -1e-6f)
                    continue;

                // safe square root, make sure not taking it of negative
                float discrim_sqrt = sqrtf(fmaxf(discrim, 0.0f));

                // add solutions to output, use quadratic formula
                push_out((-b + discrim_sqrt) / (2.0f * a));
                push_out((-b - discrim_sqrt) / (2.0f * a));
            }
        }
    }

    return out;
}

// ---- MORE INVOLVED HELPER FUNCTIONS ----

void draw_curve(const std::vector<glm::vec4>& pts, HexColor color, float width = 4.0f) {
    glMatrixMode(GL_MODELVIEW);
    glPointSize(width);
    glColor3f(color.get_r(), color.get_g(), color.get_b());

    glBegin(GL_POINTS);
        for (auto p : pts)
            glVertex4fv(glm::value_ptr(p)); // draw point
    glEnd();
}

std::vector<glm::vec4> map_local_to_world(const std::vector<glm::vec2>& pts, const glm::mat3x4& T) {
    std::vector<glm::vec4> out;

    for (auto p : pts)
        out.push_back(T * glm::vec3(p.x, p.y, 1.0f)); // convert p to homogneous then multiply

    return out;
}



#endif