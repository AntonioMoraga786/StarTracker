// code to drive the camera tracker to follow the stars
#include <stdio.h>
#include <math.h>

#include "pico/stdlib.h"


/*
IMPORTANT, FOR SOME REASON; CANT CHANGE THE MICROSTEPPING SO ITS STUCK IN 32 MICROSTEPS
*/

/*Pin Description

GPIO 0 => STEP
GPIO 1 => DIR
GPIO 2 => MS1
GPIO 3 => MS2

GPIO 4 => StartButton
GPIO 5 => RunnoutButton

GPIO 6 => RestartButton
*/

#define STEP 0
#define DIR 1
#define MS1 2
#define MS2 3
#define StartBtn 4
#define RunoutBtn 5
#define RestartBtn 6

/*Global Variables*/
double R = 730;//driving radius in mm
double ThetaBias = 3*(M_PI/180);// offset of the inital position in angle
double XPosInit ;// linear axis position from restart in mm
double XPos;
double EarthRotation = 15.04107*(M_PI/180);// earths angular rotation per Hr
double LeadScrewPitch = 1.0;// pitch of the lead screw per rotation in mm
double StepsRev = 200.0;// steps per revolution
double Microstepping = 32.0;// microsteps per step
double dX;// dX per microstep


void init() {
    stdio_init_all();

    XPosInit = -(R*tan(ThetaBias));
    XPos = XPosInit;
    dX = LeadScrewPitch/(StepsRev*Microstepping);

    // initalize all pins for the code
    gpio_init(STEP);// set step pin as SIO function
    gpio_set_dir(STEP, GPIO_OUT);// set as output
    gpio_put(STEP,0);

    gpio_init(DIR);// set dir pin as sio function
    gpio_set_dir(DIR, GPIO_OUT);// set as output
    gpio_put(DIR, 1);

    gpio_init(MS1);// set step pin as SIO function
    gpio_set_dir(MS1, GPIO_OUT);// set as output
    gpio_put(MS1,0);

    gpio_init(MS2);// set step pin as SIO function
    gpio_set_dir(MS2, GPIO_OUT);// set as output
    gpio_put(MS2,1);

    gpio_init(RestartBtn);// set step pin as SIO function
    gpio_set_dir(RestartBtn, GPIO_IN);// set as output
    gpio_pull_down(RestartBtn);

    gpio_init(RunoutBtn);// set step pin as SIO function
    gpio_set_dir(RunoutBtn, GPIO_IN);// set as output
    gpio_pull_down(RunoutBtn);

    gpio_init(StartBtn);// set step pin as SIO function
    gpio_set_dir(StartBtn, GPIO_IN);// set as output
    gpio_pull_down(StartBtn);
}

void step(uint halfPeriod) {
    gpio_put(STEP, 1);// set pin high for a step
    sleep_us(halfPeriod);


    gpio_put(STEP, 0);// set pin high for a step
    sleep_us(halfPeriod);
}

void Restart () {
    // function to return the tracker to original position, ready for tracking
    gpio_put(DIR, 0);// reverse the motor direction

    // set driver on only 1/8 microstepping for quicker centering
    gpio_put(MS1, 0);
    gpio_put(MS2, 0);

    int State = gpio_get(StartBtn);// get the state of the start button

    // loop until it hits the restart button
    while (State == 0) {
        State = gpio_get(StartBtn);// get the state of the start button

        step(100);// do a microstep
    }

    XPos = XPosInit;// restart the X position counter
}

int main() {
    init();// init all the pins
    Restart();// return to known initial position
    absolute_time_t start_time = get_absolute_time();

    while (true) {
        gpio_put(DIR, 1);// set the motor direction

        // set driver on 1/0 microstepping for quicker centering
        gpio_put(MS1, 0);
        gpio_put(MS2, 0);

        bool Tracking = true;// start tracking the sky

        int64_t Diff = absolute_time_diff_us(start_time, get_absolute_time());// time in microsteconds that has elapsed

        while (Tracking == true) {
            double dTheta = fabsf(atan((double)(XPos+dX)/R) - atan((double)XPos/R));// get the dTheta that will result from this micrstep
            double dT = 1000*0.5*(3600000)*(dTheta/EarthRotation);// get half the time in ms that earth rotates this amount

            // calculate time elapsed since the last step finished to prevent trailing
            int64_t Diff2 = absolute_time_diff_us(start_time, get_absolute_time());
            step((int)(dT+0.5*(Diff-Diff2)));

            Diff = absolute_time_diff_us(start_time, get_absolute_time());// time in microsteconds that has elapsed
            XPos += dX;// update position

            // check if any buttons have been pressed
            if (gpio_get(RunoutBtn) == 1 || gpio_get(RestartBtn) == 1) {
                // we ran out of track, or we need to reset
                Restart();
                Tracking = false;
            }
        }
    }
}