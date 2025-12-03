#ifdef ARDUINO
    #include <Arduino.h>
#endif

#define BUILDING_TEST_RUNNER_BUNDLE 1
#include "../test_common.hpp"
#include <enhanced_unity.hpp>
#include <interface/iConfigProvider.hpp>

// External declaration for enhanced Unity failure counter
extern int _enhancedUnityFailureCount;

// When this file is compiled standalone (not via the runner include), emit nothing
#ifndef BUILDING_TEST_RUNNER_BUNDLE
// Intentionally empty when not bundled by the runner
#else

// =============================================================================
// MOCK CONFIG PROVIDER FOR TESTING
// =============================================================================
#include <map>
#include <vector>
#include <string>

class MockConfigProvider : public iConfigProvider {
private:
    // Use std::string internally to avoid Arduino String's operator< issues with std::map
    std::map<std::string, std::map<std::string, std::string>> _data;
    mutable std::map<String, String> _emptySection;
    
public:
    MockConfigProvider() = default;
    virtual ~MockConfigProvider() = default;
    
    String getValue(const String& section, const String& key) const override {
        std::string sec(section.c_str());
        std::string k(key.c_str());
        auto sectionIt = _data.find(sec);
        if (sectionIt != _data.end()) {
            auto keyIt = sectionIt->second.find(k);
            if (keyIt != sectionIt->second.end()) {
                return String(keyIt->second.c_str());
            }
        }
        return "";
    }
    
    void setValue(const String& section, const String& key, const String& value) override {
        std::string sec(section.c_str());
        std::string k(key.c_str());
        std::string v(value.c_str());
        _data[sec][k] = v;
    }
    
    std::vector<String> getSections() const override {
        std::vector<String> sections;
        for (const auto& pair : _data) {
            sections.push_back(String(pair.first.c_str()));
        }
        return sections;
    }
    
    std::vector<String> getSectionNames() const override { return getSections(); }
    std::vector<String> getFormatSections() const override { return getSections(); }
    
    std::vector<String> getKeys(const String& section) const override {
        std::vector<String> keys;
        std::string sec(section.c_str());
        auto sectionIt = _data.find(sec);
        if (sectionIt != _data.end()) {
            for (const auto& pair : sectionIt->second) {
                keys.push_back(String(pair.first.c_str()));
            }
        }
        return keys;
    }
    
    const std::map<String, String>& getSection(const String& sectionName) const override {
        // This method is problematic with std::string internal storage
        // Return empty section - tests should use getValue instead
        return _emptySection;
    }
    
    bool saveConfig() override { return true; }
    bool loadConfig() override { return true; }
    
    String getUser() const override { return ""; }
    String getPassword() const override { return ""; }
    
    // Test helper - clear all data
    void clear() { _data.clear(); }
    
    // Test helper - dump contents
    void dump() {
        printf("MockConfigProvider contents:\n");
        for (const auto& section : _data) {
            printf("  [%s]\n", section.first.c_str());
            for (const auto& kv : section.second) {
                printf("    %s = %s\n", kv.first.c_str(), kv.second.c_str());
            }
        }
    }
};

// Global mock config for tests
static MockConfigProvider* mockConfig = nullptr;

// =============================================================================
// PERSISTENCE TESTS
// =============================================================================

void test_persistence_save_single_transition() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_save_single_transition", "test_persistence.hpp", __LINE__);
    
    mockConfig->clear();
    // Note: setUp() already initializes sm with runtime tables and dummy pages
    
    // Add a transition
    validationResult r = sm->addTransition(1, 0, eventDOWN, 2, 0, 10, 20, 30, 40);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(VALID), static_cast<uint8_t>(r));
    
    // Save to config
    bool result = sm->saveTables(mockConfig, "test", iUnifiedStateMachine::TableSource::RUNTIME_ONLY);
    TEST_ASSERT_TRUE_DEBUG(result);
    
    // Verify data was saved
    String p = mockConfig->getValue("trans_0", "p");
    String np = mockConfig->getValue("trans_0", "np");
    String op1 = mockConfig->getValue("trans_0", "o1");
    
    TEST_ASSERT_EQUAL_STRING_DEBUG("1", p.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("2", np.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("10", op1.c_str());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_save_multiple_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_save_multiple_transitions", "test_persistence.hpp", __LINE__);
    
    mockConfig->clear();
    // Note: Don't call clearConfiguration/InitRuntime - setUp() already did this
    // and calling InitRuntime again causes memory leaks
    
    // Add multiple transitions - check return values
    validationResult r1 = sm->addTransition(1, 0, eventDOWN, 2, 0);
    validationResult r2 = sm->addTransition(2, 0, eventRIGHT, 3, 0);
    validationResult r3 = sm->addTransition(3, 0, eventLEFT, 1, 0);
    
    // Verify transitions were added successfully
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(VALID), static_cast<uint8_t>(r1));
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(VALID), static_cast<uint8_t>(r2));
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(VALID), static_cast<uint8_t>(r3));
    
    // Save to config
    bool result = sm->saveTables(mockConfig, "test", iUnifiedStateMachine::TableSource::RUNTIME_ONLY);
    TEST_ASSERT_TRUE_DEBUG(result);
    
    // Verify all transitions were saved (store in variables to avoid temporary lifetime issues)
    String p0 = mockConfig->getValue("trans_0", "p");
    String p1 = mockConfig->getValue("trans_1", "p");
    String p2 = mockConfig->getValue("trans_2", "p");
    String tc = mockConfig->getValue("test", "transCount");
    
    TEST_ASSERT_EQUAL_STRING_DEBUG("1", p0.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("2", p1.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("3", p2.c_str());
    
    // Verify metadata
    TEST_ASSERT_EQUAL_STRING_DEBUG("3", tc.c_str());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_load_single_transition() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_load_single_transition", "test_persistence.hpp", __LINE__);
    
    mockConfig->clear();
    
    // Manually set up config data
    mockConfig->setValue("trans_0", "p", "5");
    mockConfig->setValue("trans_0", "b", "0");
    mockConfig->setValue("trans_0", "e", String(eventDOWN));
    mockConfig->setValue("trans_0", "np", "10");
    mockConfig->setValue("trans_0", "nb", "0");
    mockConfig->setValue("trans_0", "o1", "0");
    mockConfig->setValue("trans_0", "o2", "0");
    mockConfig->setValue("trans_0", "o3", "0");
    mockConfig->setValue("trans_0", "a", "0");
    
    // Create fresh state machine
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    // Load from config
    int loaded = sm->loadTables(mockConfig, "test");
    TEST_ASSERT_EQUAL_INT_DEBUG(1, loaded);
    
    // Verify transition works
    sm->putPage(5);
    sm->putButton(0);
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_load_multiple_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_load_multiple_transitions", "test_persistence.hpp", __LINE__);
    
    mockConfig->clear();
    
    // Set up multiple transitions in config
    for (int i = 0; i < 3; i++) {
        String section = "trans_" + String(i);
        mockConfig->setValue(section, "p", String(i + 1));
        mockConfig->setValue(section, "b", "0");
        mockConfig->setValue(section, "e", String(eventDOWN));
        mockConfig->setValue(section, "np", String(i + 2));
        mockConfig->setValue(section, "nb", "0");
        mockConfig->setValue(section, "o1", "0");
        mockConfig->setValue(section, "o2", "0");
        mockConfig->setValue(section, "o3", "0");
        mockConfig->setValue(section, "a", "0");
    }
    
    // Create fresh state machine
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    // Load from config
    int loaded = sm->loadTables(mockConfig, "test");
    TEST_ASSERT_EQUAL_INT_DEBUG(3, loaded);
    
    // Verify transitions work
    sm->putPage(1);
    sm->putButton(0);
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(2, sm->getStatePage());
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(3, sm->getStatePage());
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(4, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_round_trip() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_round_trip", "test_persistence.hpp", __LINE__);
    
    mockConfig->clear();
    
    // Set up state machine with transitions
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    sm->addTransition(1, 0, eventDOWN, 2, 0, 11, 22, 33, 44);
    sm->addTransition(2, 1, eventRIGHT, 3, 2, 55, 66, 77, 88);
    sm->addTransition(DONT_CARE_PAGE, 0, eventLEFT, 99, 0);
    
    // Save
    bool saveResult = sm->saveTables(mockConfig, "roundtrip", iUnifiedStateMachine::TableSource::RUNTIME_ONLY);
    TEST_ASSERT_TRUE_DEBUG(saveResult);
    
    // Clear and reload
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    int loaded = sm->loadTables(mockConfig, "roundtrip");
    TEST_ASSERT_EQUAL_INT_DEBUG(3, loaded);
    
    // Verify first transition
    sm->putPage(1);
    sm->putButton(0);
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(2, sm->getStatePage());
    
    // Verify wildcard transition
    sm->putPage(50);
    sm->putButton(0);
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_json_export() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_json_export", "test_persistence.hpp", __LINE__);
    
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    
    String json = sm->tablesToJson(iUnifiedStateMachine::TableSource::RUNTIME_ONLY);
    
    // Verify JSON contains expected fields
    TEST_ASSERT_TRUE_DEBUG(json.indexOf("\"version\":\"6.0\"") >= 0);
    TEST_ASSERT_TRUE_DEBUG(json.indexOf("\"transitions\"") >= 0);
    TEST_ASSERT_TRUE_DEBUG(json.indexOf("\"p\":1") >= 0);
    TEST_ASSERT_TRUE_DEBUG(json.indexOf("\"np\":2") >= 0);
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_json_import() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_json_import", "test_persistence.hpp", __LINE__);
    
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    // Create JSON manually
    String json = "{\"version\":\"6.0\",\"menus\":[],\"transitions\":[{\"p\":5,\"b\":0,\"e\":0,\"np\":10,\"nb\":0,\"o1\":0,\"o2\":0,\"o3\":0,\"a\":0}]}";
    
    int loaded = sm->tablesFromJson(json);
    TEST_ASSERT_EQUAL_INT_DEBUG(1, loaded);
    
    // Verify transition works
    sm->putPage(5);
    sm->putButton(0);
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_empty_tables() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_empty_tables", "test_persistence.hpp", __LINE__);
    
    mockConfig->clear();
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    // Save empty tables
    bool result = sm->saveTables(mockConfig, "empty", iUnifiedStateMachine::TableSource::RUNTIME_ONLY);
    TEST_ASSERT_TRUE_DEBUG(result);
    
    // Verify metadata shows 0 counts (store in variable to avoid temporary lifetime issues)
    String tc = mockConfig->getValue("empty", "transCount");
    TEST_ASSERT_EQUAL_STRING_DEBUG("0", tc.c_str());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_null_config() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_null_config", "test_persistence.hpp", __LINE__);
    
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    // Should handle null gracefully
    bool saveResult = sm->saveTables(nullptr, "test");
    TEST_ASSERT_FALSE_DEBUG(saveResult);
    
    int loadResult = sm->loadTables(nullptr, "test");
    TEST_ASSERT_EQUAL_INT_DEBUG(-1, loadResult);
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_wildcard_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_wildcard_transitions", "test_persistence.hpp", __LINE__);
    
    mockConfig->clear();
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    // Add transitions with wildcards
    sm->addTransition(DONT_CARE_PAGE, 0, eventDOWN, 10, 0);
    sm->addTransition(1, DONT_CARE_BUTTON, eventRIGHT, 20, 0);
    sm->addTransition(2, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 30, 0);
    
    // Save
    bool result = sm->saveTables(mockConfig, "wildcards", iUnifiedStateMachine::TableSource::RUNTIME_ONLY);
    TEST_ASSERT_TRUE_DEBUG(result);
    
    // Verify wildcards were saved correctly
    TEST_ASSERT_EQUAL_STRING_DEBUG(String(DONT_CARE_PAGE).c_str(), mockConfig->getValue("trans_0", "p").c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG(String(DONT_CARE_BUTTON).c_str(), mockConfig->getValue("trans_1", "b").c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG(String(DONT_CARE_EVENT).c_str(), mockConfig->getValue("trans_2", "e").c_str());
    
    // Clear and reload
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    int loaded = sm->loadTables(mockConfig, "wildcards");
    TEST_ASSERT_EQUAL_INT_DEBUG(3, loaded);
    
    // Verify wildcards work after load
    sm->putPage(50);  // Any page
    sm->putButton(0);
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_persistence_op_fields() {
    ENHANCED_UNITY_START_TEST_METHOD("test_persistence_op_fields", "test_persistence.hpp", __LINE__);
    
    mockConfig->clear();
    sm->clearConfiguration();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    
    // Add transition with all op fields set
    sm->addTransition(1, 2, eventDOWN, 3, 4, 100, 150, 200, 250);
    
    // Save
    bool result = sm->saveTables(mockConfig, "ops", iUnifiedStateMachine::TableSource::RUNTIME_ONLY);
    TEST_ASSERT_TRUE_DEBUG(result);
    
    // Verify all fields were saved (store in variables to avoid temporary lifetime issues)
    String p = mockConfig->getValue("trans_0", "p");
    String b = mockConfig->getValue("trans_0", "b");
    String np = mockConfig->getValue("trans_0", "np");
    String nb = mockConfig->getValue("trans_0", "nb");
    String o1 = mockConfig->getValue("trans_0", "o1");
    String o2 = mockConfig->getValue("trans_0", "o2");
    String o3 = mockConfig->getValue("trans_0", "o3");
    String a = mockConfig->getValue("trans_0", "a");
    
    TEST_ASSERT_EQUAL_STRING_DEBUG("1", p.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("2", b.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("3", np.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("4", nb.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("100", o1.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("150", o2.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("200", o3.c_str());
    TEST_ASSERT_EQUAL_STRING_DEBUG("250", a.c_str());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Helper to set up mock config before persistence tests
void persistence_test_setup() {
    if (!mockConfig) {
        mockConfig = new MockConfigProvider();
    }
    mockConfig->clear();
}

void persistence_test_teardown() {
    // Keep mockConfig alive across tests
}

// Expose registration function for shared runner
void register_persistence_tests() {
    // Set up mock config once
    persistence_test_setup();
    
    RUN_TEST_DEBUG(test_persistence_save_single_transition);
    RUN_TEST_DEBUG(test_persistence_save_multiple_transitions);
    RUN_TEST_DEBUG(test_persistence_load_single_transition);
    RUN_TEST_DEBUG(test_persistence_load_multiple_transitions);
    RUN_TEST_DEBUG(test_persistence_round_trip);
    RUN_TEST_DEBUG(test_persistence_json_export);
    RUN_TEST_DEBUG(test_persistence_json_import);
    RUN_TEST_DEBUG(test_persistence_empty_tables);
    RUN_TEST_DEBUG(test_persistence_null_config);
    RUN_TEST_DEBUG(test_persistence_wildcard_transitions);
    RUN_TEST_DEBUG(test_persistence_op_fields);
}

#endif // BUILDING_TEST_RUNNER_BUNDLE


