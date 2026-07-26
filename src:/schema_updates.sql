-- ============================================================
-- SCHEMA UPDATES for Nepal Trek Planner
-- Run this AFTER nepal_trek_planner.sql (or re-run the whole
-- thing if you're comfortable dropping your existing data).
--
-- Adds:
--   1. Forgot-password support (security question/answer)
--   2. Real guide-locking: a guide can't be assigned to two
--      active (Pending/Confirmed) bookings at the same time
-- ============================================================

USE nepal_trek_planner;

-- ------------------------------------------------------------
-- 1. Forgot password columns
-- ------------------------------------------------------------
ALTER TABLE Users
    ADD COLUMN security_question VARCHAR(255) NULL,
    ADD COLUMN security_answer_hash VARCHAR(255) NULL;

-- ------------------------------------------------------------
-- 2. Guide locking - replace sp_assign_guide with a version
--    that actually rejects double-booked guides and tells
--    the caller why.
-- ------------------------------------------------------------
DROP PROCEDURE IF EXISTS sp_assign_guide;

DELIMITER //

CREATE PROCEDURE sp_assign_guide(
    IN p_booking_id INT,
    IN p_guide_id INT,
    OUT p_success BOOLEAN,
    OUT p_message VARCHAR(255)
)
BEGIN
    DECLARE conflict_count INT DEFAULT 0;

    -- Is this guide already tied to a Pending/Confirmed booking
    -- other than the one we're trying to assign them to?
    SELECT COUNT(*) INTO conflict_count
    FROM Booking_Guides bg
    JOIN Bookings b ON bg.booking_id = b.booking_id
    WHERE bg.guide_id = p_guide_id
      AND b.status IN ('Pending', 'Confirmed')
      AND bg.booking_id != p_booking_id;

    IF conflict_count > 0 THEN
        SET p_success = FALSE;
        SET p_message = 'This guide is already assigned to another active trip.';

    ELSEIF EXISTS (
        SELECT 1 FROM Booking_Guides
        WHERE booking_id = p_booking_id AND guide_id = p_guide_id
    ) THEN
        SET p_success = FALSE;
        SET p_message = 'This guide is already assigned to this booking.';

    ELSE
        INSERT INTO Booking_Guides (booking_id, guide_id) VALUES (p_booking_id, p_guide_id);
        SET p_success = TRUE;
        SET p_message = 'Guide assigned successfully.';
    END IF;
END //

DELIMITER ;

-- ------------------------------------------------------------
-- 3. Convenience view: guides who are currently free
--    (not on any Pending/Confirmed booking right now)
-- ------------------------------------------------------------
CREATE OR REPLACE VIEW View_Available_Guides AS
SELECT g.*
FROM Guides g
WHERE g.guide_id NOT IN (
    SELECT bg.guide_id
    FROM Booking_Guides bg
    JOIN Bookings b ON bg.booking_id = b.booking_id
    WHERE b.status IN ('Pending', 'Confirmed')
);
