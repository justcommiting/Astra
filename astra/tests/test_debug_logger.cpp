/**
 * test_debug_logger.cpp - Unit tests for the debug logger
 * 
 * Uses Catch2 testing framework.
 */

#include <catch2/catch_test_macros.hpp>
#include "debug/DebugLogger.hpp"
#include <sstream>
#include <iostream>

using namespace astra;

TEST_CASE("DebugLogger singleton works", "[debug]") {
    auto& logger1 = DebugLogger::instance();
    auto& logger2 = DebugLogger::instance();
    
    REQUIRE(&logger1 == &logger2);
}

TEST_CASE("DebugLogger level setting", "[debug]") {
    auto& logger = DebugLogger::instance();
    
    logger.setLevel(DebugLevel::Info);
    REQUIRE(logger.getLevel() == DebugLevel::Info);
    
    logger.setLevel(DebugLevel::Verbose);
    REQUIRE(logger.getLevel() == DebugLevel::Verbose);
    
    logger.setLevel(DebugLevel::None);
    REQUIRE(logger.getLevel() == DebugLevel::None);
}

TEST_CASE("DebugLogger shouldLog with different levels", "[debug]") {
    auto& logger = DebugLogger::instance();
    
    SECTION("None level logs nothing") {
        logger.setLevel(DebugLevel::None);
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Error));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Warning));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Info));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Verbose));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Trace));
    }
    
    SECTION("Error level logs only errors") {
        logger.setLevel(DebugLevel::Error);
        REQUIRE(logger.shouldLog(DebugLevel::Error));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Warning));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Info));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Verbose));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Trace));
    }
    
    SECTION("Warning level logs warnings and errors") {
        logger.setLevel(DebugLevel::Warning);
        REQUIRE(logger.shouldLog(DebugLevel::Error));
        REQUIRE(logger.shouldLog(DebugLevel::Warning));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Info));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Verbose));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Trace));
    }
    
    SECTION("Info level logs info, warnings and errors") {
        logger.setLevel(DebugLevel::Info);
        REQUIRE(logger.shouldLog(DebugLevel::Error));
        REQUIRE(logger.shouldLog(DebugLevel::Warning));
        REQUIRE(logger.shouldLog(DebugLevel::Info));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Verbose));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Trace));
    }
    
    SECTION("Verbose level logs verbose and below") {
        logger.setLevel(DebugLevel::Verbose);
        REQUIRE(logger.shouldLog(DebugLevel::Error));
        REQUIRE(logger.shouldLog(DebugLevel::Warning));
        REQUIRE(logger.shouldLog(DebugLevel::Info));
        REQUIRE(logger.shouldLog(DebugLevel::Verbose));
        REQUIRE_FALSE(logger.shouldLog(DebugLevel::Trace));
    }
    
    SECTION("Trace level logs everything") {
        logger.setLevel(DebugLevel::Trace);
        REQUIRE(logger.shouldLog(DebugLevel::Error));
        REQUIRE(logger.shouldLog(DebugLevel::Warning));
        REQUIRE(logger.shouldLog(DebugLevel::Info));
        REQUIRE(logger.shouldLog(DebugLevel::Verbose));
        REQUIRE(logger.shouldLog(DebugLevel::Trace));
    }
}

TEST_CASE("DebugLogger configuration options", "[debug]") {
    auto& logger = DebugLogger::instance();
    
    // Test that these don't crash - we can't easily test output
    logger.setUseColors(false);
    logger.setShowTimestamps(true);
    logger.setShowCategories(false);
    
    // Reset to defaults
    logger.setUseColors(true);
    logger.setShowTimestamps(false);
    logger.setShowCategories(true);
}

TEST_CASE("DebugLogger log function doesn't crash", "[debug]") {
    auto& logger = DebugLogger::instance();
    logger.setLevel(DebugLevel::Info);
    
    // These should not crash
    logger.log(DebugLevel::Info, DebugCategory::General, "Test message");
    logger.log(DebugLevel::Error, DebugCategory::Interpreter, "Error message");
    logger.log(DebugLevel::Warning, DebugCategory::Codegen, "Warning message");
    
    // Verbose shouldn't log at Info level
    logger.log(DebugLevel::Verbose, DebugCategory::Parser, "Verbose message");
}

TEST_CASE("DebugLogger indented logging", "[debug]") {
    auto& logger = DebugLogger::instance();
    logger.setLevel(DebugLevel::Verbose);
    
    // These should not crash
    logger.logIndented(DebugLevel::Verbose, DebugCategory::Interpreter, "Indented", 1);
    logger.logIndented(DebugLevel::Verbose, DebugCategory::Interpreter, "More indented", 2);
    logger.logIndented(DebugLevel::Verbose, DebugCategory::Interpreter, "Even more", 3);
}

TEST_CASE("DEBUG_LOG macro works", "[debug]") {
    auto& logger = DebugLogger::instance();
    logger.setLevel(DebugLevel::Info);
    
    // Should not crash
    DEBUG_LOG(DebugLevel::Info, DebugCategory::General, "Test " << "message " << 123);
    
    // Should not log (higher level)
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::General, "Should not appear");
}

TEST_CASE("DEBUG_LOG_INDENT macro works", "[debug]") {
    auto& logger = DebugLogger::instance();
    logger.setLevel(DebugLevel::Verbose);
    
    // Should not crash
    DEBUG_LOG_INDENT(DebugLevel::Verbose, DebugCategory::Interpreter, 
                     "Indented " << "message", 2);
}

TEST_CASE("DebugScope RAII helper", "[debug]") {
    auto& logger = DebugLogger::instance();
    logger.setLevel(DebugLevel::Verbose);
    
    // Test that scope entry and exit messages work
    {
        DebugScope scope(DebugLevel::Verbose, DebugCategory::Interpreter, "test_function");
        // Scope is active here
    }
    // Scope destructor called here
}

TEST_CASE("DEBUG_SCOPE macro works", "[debug]") {
    auto& logger = DebugLogger::instance();
    logger.setLevel(DebugLevel::Verbose);
    
    {
        DEBUG_SCOPE(DebugLevel::Verbose, DebugCategory::Codegen, "compile_function");
        // Do some work
    }
}

TEST_CASE("DebugLogger handles all categories", "[debug]") {
    auto& logger = DebugLogger::instance();
    logger.setLevel(DebugLevel::Info);
    
    // Test all categories
    logger.log(DebugLevel::Info, DebugCategory::Lexer, "Lexer message");
    logger.log(DebugLevel::Info, DebugCategory::Parser, "Parser message");
    logger.log(DebugLevel::Info, DebugCategory::Interpreter, "Interpreter message");
    logger.log(DebugLevel::Info, DebugCategory::Codegen, "Codegen message");
    logger.log(DebugLevel::Info, DebugCategory::Runtime, "Runtime message");
    logger.log(DebugLevel::Info, DebugCategory::General, "General message");
}
