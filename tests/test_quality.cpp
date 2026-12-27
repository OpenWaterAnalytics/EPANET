/*
 ******************************************************************************
 Project:      OWA EPANET
 Version:      2.3
 Module:       test_quality.cpp
 Description:  Tests EPANET toolkit api functions
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 Last Updated: 03/21/2019
 ******************************************************************************
*/

#include <boost/test/unit_test.hpp>

#include <cmath>
#include <fstream>

#include "test_toolkit.hpp"


BOOST_AUTO_TEST_SUITE (test_quality)

BOOST_FIXTURE_TEST_CASE(test_solveQ, FixtureOpenClose)
{
    error = EN_solveH(ph);
    BOOST_REQUIRE(error == 0);

    error = EN_solveQ(ph);
    BOOST_REQUIRE(error == 0);

    error = EN_report(ph);
    BOOST_REQUIRE(error == 0);
}

BOOST_FIXTURE_TEST_CASE(test_qual_step, FixtureOpenClose)
{
    int flag = 0;
    long t, tstep;

    error = EN_solveH(ph);
    BOOST_REQUIRE(error == 0);

    error = EN_openQ(ph);
    BOOST_REQUIRE(error == 0);

    error = EN_initQ(ph, flag);
    BOOST_REQUIRE(error == 0);

    do {
        error = EN_runQ(ph, &t);
        BOOST_REQUIRE(error == 0);

        error = EN_stepQ(ph, &tstep);
        BOOST_REQUIRE(error == 0);

    } while (tstep > 0);

    error = EN_closeQ(ph);
    BOOST_REQUIRE(error == 0);
}

BOOST_FIXTURE_TEST_CASE(test_progressive_step, FixtureOpenClose)
{
    int flag = EN_NOSAVE;
    long t, tstep_h, tstep_q;

    error = EN_openH(ph);
    BOOST_REQUIRE(error == 0);

    error = EN_initH(ph, flag);
    BOOST_REQUIRE(error == 0);

    error = EN_openQ(ph);
    BOOST_REQUIRE(error == 0);

    error = EN_initQ(ph, flag);
    BOOST_REQUIRE(error == 0);

    do {
        error = EN_runH(ph, &t);
        BOOST_REQUIRE(error == 0);

        error = EN_runQ(ph, &t);
        BOOST_REQUIRE(error == 0);

        error = EN_nextH(ph, &tstep_h);
        BOOST_REQUIRE(error == 0);

        error = EN_nextQ(ph, &tstep_q);
        BOOST_REQUIRE(error == 0);

    } while (tstep_h > 0);

    error = EN_closeH(ph);
    BOOST_REQUIRE(error == 0);

    error = EN_closeQ(ph);
    BOOST_REQUIRE(error == 0);

}

BOOST_FIXTURE_TEST_CASE(test_michaelis_menten_reaction_orders, FixtureOpenClose)
{
    double value = 0.0;

    error = EN_setoption(ph, EN_BULKORDER, -1.0);
    BOOST_REQUIRE(error == 0);
    error = EN_getoption(ph, EN_BULKORDER, &value);
    BOOST_REQUIRE(error == 0);
    BOOST_CHECK(value == -1.0);

    error = EN_setoption(ph, EN_TANKORDER, -1.0);
    BOOST_REQUIRE(error == 0);
    error = EN_getoption(ph, EN_TANKORDER, &value);
    BOOST_REQUIRE(error == 0);
    BOOST_CHECK(value == -1.0);

    // Wall reaction order remains restricted to zero or one.
    error = EN_setoption(ph, EN_WALLORDER, -1.0);
    BOOST_CHECK(error == 213);

    error = EN_setoption(ph, EN_CONCENLIMIT, 1.0);
    BOOST_REQUIRE(error == 0);
    error = EN_solveH(ph);
    BOOST_REQUIRE(error == 0);
    error = EN_solveQ(ph);
    BOOST_REQUIRE(error == 0);
}

BOOST_AUTO_TEST_CASE(test_DW_roughness_correlation_units)
{
    // The same pipe described in US and in SI units: D = 1 ft,
    // e = 0.00085 ft and a roughness correlation of F = -5 ft/day,
    // which gives a wall coeff. of F / |log(e/D)|
    const double expected = -5.0 / std::fabs(std::log(0.00085));
    const double MperFT = 0.3048;
    const char *units[] = {"GPM", "LPS"};
    const char *pipe[] = {"P R J 1000 12 0.85", "P R J 304.8 304.8 0.25908"};
    const char *factor[] = {"-5.0", "-1.524"};

    for (int i = 0; i < 2; i++)
    {
        std::ofstream inp(DATA_PATH_TMP);
        inp << "[JUNCTIONS]\nJ 0 10\n[RESERVOIRS]\nR 100\n"
            << "[PIPES]\n" << pipe[i] << "\n"
            << "[REACTIONS]\nROUGHNESS CORRELATION " << factor[i] << "\n"
            << "[OPTIONS]\nUNITS " << units[i] << "\nHEADLOSS D-W\n"
            << "QUALITY Chlorine mg/L\n[END]\n";
        inp.close();

        double kw = 0.0;
        EN_Project ph = NULL;
        EN_createproject(&ph);
        int error = EN_open(ph, DATA_PATH_TMP, DATA_PATH_RPT, "");
        BOOST_REQUIRE(error == 0);
        error = EN_getlinkvalue(ph, 1, EN_KWALL, &kw);
        BOOST_REQUIRE(error == 0);
        EN_close(ph);
        EN_deleteproject(ph);

        if (i == 1) kw /= MperFT;     // m/day to ft/day
        BOOST_CHECK_CLOSE(kw, expected, 0.001);
    }
}

BOOST_AUTO_TEST_SUITE_END()
