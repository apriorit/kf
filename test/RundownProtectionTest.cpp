#include "pch.h"
#include <kf/RundownProtection.h>
#include <mutex>

static_assert(!std::is_copy_constructible<kf::RundownProtection>::value, "RundownProtection must not be copy constructed");
static_assert(!std::is_copy_assignable<kf::RundownProtection>::value, "RundownProtection must not be copy assigned");

SCENARIO("kf::RundownProtection")
{
    GIVEN("A newly constructed RundownProtection")
    {
        kf::RundownProtection rundown;

        WHEN("acquire is called")
        {
            bool acquired = rundown.acquire();

            THEN("Protection is acquired")
            {
                REQUIRE(acquired);
            }

            rundown.release();
        }

        WHEN("acquire is called with a count")
        {
            bool acquired = rundown.acquire(5);

            THEN("Protection is acquired")
            {
                REQUIRE(acquired);
            }

            rundown.release(5);
        }

        WHEN("acquire is called several times")
        {
            bool acquired1 = rundown.acquire();
            bool acquired2 = rundown.acquire();

            THEN("All acquisitions succeed")
            {
                REQUIRE(acquired1);
                REQUIRE(acquired2);
            }

            rundown.release();
            rundown.release();
        }

        WHEN("try_lock is called")
        {
            bool locked = rundown.try_lock();

            THEN("Protection is acquired")
            {
                REQUIRE(locked);
            }

            rundown.unlock();
        }

        WHEN("std::unique_lock with std::try_to_lock is used")
        {
            std::unique_lock lock{ rundown, std::try_to_lock };

            THEN("The lock owns the protection")
            {
                REQUIRE(lock.owns_lock());
                REQUIRE(static_cast<bool>(lock));
            }
        }

        WHEN("Protection is acquired and released, then waitForRelease is called")
        {
            REQUIRE(rundown.acquire());
            rundown.release();
            rundown.waitForRelease();

            THEN("Subsequent acquire fails")
            {
                REQUIRE(!rundown.acquire());
            }
        }

        WHEN("std::unique_lock is released, then waitForRelease is called")
        {
            {
                std::unique_lock lock{ rundown, std::try_to_lock };
                REQUIRE(lock.owns_lock());
            }

            rundown.waitForRelease();

            THEN("Subsequent acquire fails")
            {
                REQUIRE(!rundown.acquire());
            }
        }

        WHEN("waitForRelease is called without outstanding acquisitions")
        {
            rundown.waitForRelease();

            THEN("acquire fails")
            {
                REQUIRE(!rundown.acquire());
            }

            THEN("acquire with a count fails")
            {
                REQUIRE(!rundown.acquire(3));
            }

            THEN("try_lock fails")
            {
                REQUIRE(!rundown.try_lock());
            }

            THEN("std::unique_lock with std::try_to_lock does not own the protection")
            {
                std::unique_lock lock{ rundown, std::try_to_lock };
                REQUIRE(!lock.owns_lock());
            }
        }

        WHEN("waitForRelease, completed and reInitialize are called")
        {
            rundown.waitForRelease();
            rundown.completed();
            rundown.reInitialize();

            THEN("acquire succeeds again")
            {
                REQUIRE(rundown.acquire());
                rundown.release();
            }
        }

        WHEN("waitForRelease and reInitialize are called")
        {
            rundown.waitForRelease();
            rundown.reInitialize();

            THEN("acquire succeeds again")
            {
                REQUIRE(rundown.acquire());
                rundown.release();
            }
        }

        WHEN("Converted to PEX_RUNDOWN_REF")
        {
            PEX_RUNDOWN_REF ref = rundown;

            THEN("The pointer is valid and can be used with native API")
            {
                REQUIRE(ref != nullptr);
                REQUIRE(ExAcquireRundownProtection(ref));
                ExReleaseRundownProtection(ref);
            }
        }
    }
}
