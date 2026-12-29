# The order here is also the execution order. Unit and integration suites can share a name.
UNIT_TESTS := \
    tests/unit/dataHeader/build/UnitTestDataHeader \
    tests/unit/application/build/UnitTestApplication \
    tests/unit/objectData/build/UnitTestObjectData \
    tests/unit/standardData/build/UnitTestStandardData \
    tests/unit/html/build/UnitTestHTML \
    tests/unit/json/build/UnitTestJson \
    tests/unit/table/build/UnitTestTable \
    tests/unit/helper/build/UnitTestHelper \
    tests/unit/timer/build/UnitTestTimer \
    tests/unit/io/build/UnitTestIo \
    tests/unit/sha256/build/UnitTestSha256 \
    tests/unit/authorization/build/UnitTestAuthorization \
    tests/unit/sha1/build/UnitTestSha1 \
    tests/unit/basicSString/build/UnitTestBasicSString \
    tests/unit/persistence/build/UnitTestPersistence \
    tests/unit/test/build/UnitTestTest \
    tests/unit/lock/build/UnitTestLock \
    tests/unit/log/build/UnitTestLog \
    tests/unit/signalHandler/build/UnitTestSignalHandler \
    tests/unit/server/build/UnitTestServer \
    tests/unit/connection/build/UnitTestConnection \
    tests/unit/http/build/UnitTestHttp \
    tests/unit/webSocketEvents/build/UnitTestWebSocketEvents

INTEGRATION_TESTS := \
    tests/integration/applicationHandlers/build/TestApplicationHandlers \
    tests/integration/objectProtocol/build/TestObjectProtocol \
    tests/integration/http/build/TestHttp \
    tests/integration/webSocketProtocol/build/TestWebSocketProtocol \
    tests/integration/webSocketEventsTransport/build/TestWebSocketEventsTransport

TESTS := $(UNIT_TESTS) $(INTEGRATION_TESTS)

.PHONY: tests unit integration
tests: unit integration
unit: $(UNIT_TESTS)
integration: $(INTEGRATION_TESTS)

.PHONY: check run-tests
check: library $(MANAGER) $(TESTS)
run-tests: $(TESTS)

# Derive test-<suite> from tests/<category>/<suite>/build/<executable>.
SUITE_DIRS := $(patsubst %/build/,%,$(dir $(TESTS)))
SUITES := $(sort $(notdir $(SUITE_DIRS)))
SUITE_TARGETS := $(addprefix test-,$(SUITES))

.PHONY: $(SUITE_TARGETS)
$(foreach suite,$(SUITES), \
    $(eval test-$(suite): \
        $(filter tests/unit/$(suite)/%,$(UNIT_TESTS)) \
        $(filter tests/integration/$(suite)/%,$(INTEGRATION_TESTS))))

# test-http runs both suites. These targets select just one of them.
.PHONY: test-unit-http test-integration-http
test-unit-http: $(filter tests/unit/http/%,$(UNIT_TESTS))
test-integration-http: $(filter tests/integration/http/%,$(INTEGRATION_TESTS))

# Compile in parallel, then run one executable at a time and stop at the first failure.
check run-tests $(SUITE_TARGETS) test-unit-http test-integration-http:
	@set -e; \
	for binary in $(filter tests/%,$^); do \
		echo "Running $$binary"; \
		"$$binary"; \
	done