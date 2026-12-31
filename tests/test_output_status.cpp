/*
 *   test_output_status.cpp
 *
 *   Regression test for issue #893: the binary output file must give a pump
 *   that exceeds its maximum flow the same status (XFLOW) as the toolkit.
 */

#define BOOST_TEST_MODULE "output_status"

#include <cstdio>

#include <boost/test/unit_test.hpp>

#include "epanet2_2.h"
#include "epanet_output.h"


BOOST_AUTO_TEST_CASE(test_pump_xflow_in_output_file)
{
    const char *outFile = "test_output_status.out";
    EN_Project ph = NULL;
    int error, r1, j1, r2, pump, pipe, curve;
    double x[1] = {100.0}, y[1] = {50.0};
    double state;

    error = EN_createproject(&ph);
    BOOST_REQUIRE(error == 0);
    error = EN_init(ph, "", outFile, EN_GPM, EN_HW);
    BOOST_REQUIRE(error == 0);

    // A reservoir at 300 ft feeds a pump that discharges through a short,
    // wide pipe into a reservoir at 50 ft. The single-point curve (100 gpm
    // at 50 ft) gives a maximum flow of 200 gpm; the 250 ft drop pushes the
    // pump to about 430 gpm, well past it.
    error = EN_addnode(ph, "R1", EN_RESERVOIR, &r1);
    BOOST_REQUIRE(error == 0);
    error = EN_setnodevalue(ph, r1, EN_ELEVATION, 300.0);
    BOOST_REQUIRE(error == 0);
    error = EN_addnode(ph, "J1", EN_JUNCTION, &j1);
    BOOST_REQUIRE(error == 0);
    error = EN_addnode(ph, "R2", EN_RESERVOIR, &r2);
    BOOST_REQUIRE(error == 0);
    error = EN_setnodevalue(ph, r2, EN_ELEVATION, 50.0);
    BOOST_REQUIRE(error == 0);

    error = EN_addcurve(ph, "C1");
    BOOST_REQUIRE(error == 0);
    error = EN_getcurveindex(ph, "C1", &curve);
    BOOST_REQUIRE(error == 0);
    error = EN_setcurve(ph, curve, x, y, 1);
    BOOST_REQUIRE(error == 0);

    error = EN_addlink(ph, "P1", EN_PUMP, "R1", "J1", &pump);
    BOOST_REQUIRE(error == 0);
    error = EN_setlinkvalue(ph, pump, EN_PUMP_HCURVE, curve);
    BOOST_REQUIRE(error == 0);
    error = EN_addlink(ph, "L1", EN_PIPE, "J1", "R2", &pipe);
    BOOST_REQUIRE(error == 0);
    error = EN_setlinkvalue(ph, pipe, EN_LENGTH, 100.0);
    BOOST_REQUIRE(error == 0);
    error = EN_setlinkvalue(ph, pipe, EN_DIAMETER, 24.0);
    BOOST_REQUIRE(error == 0);
    error = EN_setlinkvalue(ph, pipe, EN_ROUGHNESS, 130.0);
    BOOST_REQUIRE(error == 0);

    // Solve, and make sure the scenario really reaches XFLOW before
    // checking the output file (warnings are below 100)
    error = EN_solveH(ph);
    BOOST_REQUIRE(error < 100);
    error = EN_getlinkvalue(ph, pump, EN_PUMP_STATE, &state);
    BOOST_REQUIRE(error == 0);
    BOOST_REQUIRE((int)state == EN_PUMP_XFLOW);

    error = EN_saveH(ph);
    BOOST_REQUIRE(error < 100);
    error = EN_close(ph);
    BOOST_REQUIRE(error == 0);
    error = EN_deleteproject(ph);
    BOOST_REQUIRE(error == 0);

    // Read the pump's status for the only reporting period
    ENR_Handle h = NULL;
    float *status = NULL;
    int length = 0;

    error = ENR_init(&h);
    BOOST_REQUIRE(error == 0);
    error = ENR_open(h, outFile);
    BOOST_REQUIRE(error < 100);
    error = ENR_getLinkAttribute(h, 0, ENR_status, &status, &length);
    BOOST_REQUIRE(error == 0);
    BOOST_REQUIRE(length >= pump);

    // The array is indexed from 0, link indexes from 1
    BOOST_CHECK_EQUAL((int)status[pump - 1], EN_PUMP_XFLOW);

    ENR_free((void **)&status);
    ENR_close(&h);
    std::remove(outFile);
}
