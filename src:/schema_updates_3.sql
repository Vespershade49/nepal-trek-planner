-- ============================================================
-- SCHEMA UPDATES 3 for Nepal Trek Planner
-- Run this AFTER schema_updates_2.sql
--
-- Adds a real, working email-based password reset: a random
-- code gets emailed to the user, they type it into the app,
-- it's checked against a hash (never stored in plain text) and
-- expires after 15 minutes.
-- ============================================================

USE nepal_trek_planner;

ALTER TABLE Users
    ADD COLUMN reset_code_hash VARCHAR(255) NULL,
    ADD COLUMN reset_code_expires DATETIME NULL;
