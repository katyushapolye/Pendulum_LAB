#include <SFML/Graphics.hpp>
#include <math.h>
#define M_PI 3.14159265358979323846

static double dt = 0.016; //in seconds
static double l  = 1.0; //in meters
static double l2  = 1.0; //in meters
static double m = 1.0; //in kg
static double m2 = 1.0; //in kg
static double g = 9.8f; //donwards is positive in the coord system  (in m/s/s)


struct Derivatives {
    double theta1_dot;
    double theta2_dot;
    double theta1_ddot;
    double theta2_ddot;
};

struct PendulumState {
    sf::Angle theta;
    sf::Angle theta_dot;
};

struct Simulation {
    PendulumState p1;
    PendulumState p2;

    double time = 0.0;

    std::vector<double> theta1_hist;

    std::vector<double> x1_hist;
    std::vector<double> y1_hist;
    std::vector<double> x2_hist;
    std::vector<double> y2_hist;

    std::vector<double> Ek_hist;
    std::vector<double> Ep_hist;
    std::vector<double> Et_hist;
    std::vector<double> t_hist;
};


//retuns the XY postion of a coordinate considering the origin is at the pivot
sf::Vector2<float> AngleToPosition(double angle,double l){
    return sf::Vector2<float>(sin(angle)*l,-cos(angle)*l); //test

}

Derivatives computeDerivatives(double theta1, double theta2, double theta1_dot, double theta2_dot) {
    Derivatives d;
    

    d.theta1_dot = theta1_dot;
    d.theta2_dot = theta2_dot;
    

    double term1 = -g*(2*m + m2)*sin(theta1);
    double term2 = -m2*g*sin(theta1 - 2*theta2);
    double term3 = -2*sin(theta1 - theta2)*m2*(pow(theta2_dot, 2)*l2 + pow(theta1_dot, 2)*l*cos(theta1 - theta2));
    double term4 = l*(2*m + m2 - m2*cos(2*theta1 - 2*theta2));
    d.theta1_ddot = (term1 + term2 + term3)/term4;
    

    double term2_1 = 2*sin(theta1 - theta2)*(pow(theta1_dot, 2)*l*(m + m2) + g*(m + m2)*cos(theta1) + pow(theta2_dot, 2)*l2*m2*cos(theta1 - theta2));
    double term2_2 = l*(2*m + m2 - m2*cos(2*theta1 - 2*theta2));
    d.theta2_ddot = term2_1/term2_2;
    
    return d;
}

float wrapPi(float a)
{
    a = std::fmod(a + M_PI, 2.0f * M_PI);
    if (a < 0) a += 2.0f * M_PI;
    return a - M_PI;
}