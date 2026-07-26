-- ============================================================
-- SCHEMA UPDATES 2 for Nepal Trek Planner
-- Run this AFTER schema_updates.sql
-- ============================================================

USE nepal_trek_planner;

-- ------------------------------------------------------------
-- 1. New procedure: create a booking with an EXPLICIT total cost.
--    This is what lets a booking use the real number the Budget
--    Calculator worked out (entry fees + accommodation + food +
--    transport) instead of silently recalculating a smaller
--    "trek base price only" number behind the scenes.
-- ------------------------------------------------------------
DROP PROCEDURE IF EXISTS sp_create_booking_with_cost;

DELIMITER //

CREATE PROCEDURE sp_create_booking_with_cost(
    IN p_user_id INT,
    IN p_trek_id INT,
    IN p_start_date DATE,
    IN p_num_people INT,
    IN p_total_cost DECIMAL(10,2)
)
BEGIN
    INSERT INTO Bookings (user_id, trek_id, start_date, num_people, total_cost, status)
    VALUES (p_user_id, p_trek_id, p_start_date, p_num_people, p_total_cost, 'Pending');

    SELECT LAST_INSERT_ID() AS new_booking_id, p_total_cost AS calculated_cost;
END //

DELIMITER ;

-- ------------------------------------------------------------
-- 2. Why "no guides available" was happening:
--    Your original sample data (from nepal_trek_planner.sql,
--    section 2) already assigns all 5 sample guides to Confirmed/
--    Pending bookings:
--        (1,2), (2,4), (3,1), (4,5), (6,3)
--    Once guide-locking went live, every one of those guides
--    correctly shows as "busy" - because, according to the data,
--    they are. That's the locking logic working as intended, not
--    a bug - but it does mean your test data leaves nobody free.
--
--    Uncomment and run the line below to clear those sample
--    assignments so all 5 guides show up as available again.
--    (This only removes the guide<->booking links - it does NOT
--    delete the guides or the bookings themselves.)
-- ------------------------------------------------------------

-- DELETE FROM Booking_Guides;
