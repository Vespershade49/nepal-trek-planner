-- ============================================================
-- NEPAL TOURIST TREK PLANNER — DATABASE
-- Updated version: fixed constraints + expanded sample data
-- + views, stored procedures, functions, and triggers
-- ============================================================

DROP DATABASE IF EXISTS nepal_trek_planner;
CREATE DATABASE nepal_trek_planner;
USE nepal_trek_planner;

-- ============================================================
-- 1. TABLES
-- ============================================================

-- USERS TABLE
CREATE TABLE Users (
    user_id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    email VARCHAR(100) UNIQUE NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    nationality VARCHAR(50),
    contact VARCHAR(20),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- TREKS TABLE
CREATE TABLE Treks (
    trek_id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    region VARCHAR(50),
    difficulty_level ENUM('Easy', 'Moderate', 'Hard', 'Extreme') NOT NULL DEFAULT 'Moderate',
    duration_days INT NOT NULL,
    base_cost DECIMAL(10,2) NOT NULL,
    max_altitude INT,
    description TEXT
);

-- GUIDES TABLE
CREATE TABLE Guides (
    guide_id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    license_number VARCHAR(50) UNIQUE,
    languages VARCHAR(100),
    experience_years INT,
    rating DECIMAL(3,2) CHECK (rating BETWEEN 0 AND 5),
    contact VARCHAR(20)
);

-- BOOKINGS TABLE
CREATE TABLE Bookings (
    booking_id INT AUTO_INCREMENT PRIMARY KEY,
    user_id INT NOT NULL,
    trek_id INT NOT NULL,
    start_date DATE NOT NULL,
    num_people INT DEFAULT 1 CHECK (num_people > 0),
    total_cost DECIMAL(10,2),
    status ENUM('Pending', 'Confirmed', 'Cancelled') DEFAULT 'Pending',
    booked_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES Users(user_id) ON DELETE CASCADE,
    FOREIGN KEY (trek_id) REFERENCES Treks(trek_id) ON DELETE RESTRICT
);

-- BOOKING_GUIDES TABLE (many-to-many join)
CREATE TABLE Booking_Guides (
    id INT AUTO_INCREMENT PRIMARY KEY,
    booking_id INT NOT NULL,
    guide_id INT NOT NULL,
    FOREIGN KEY (booking_id) REFERENCES Bookings(booking_id) ON DELETE CASCADE,
    FOREIGN KEY (guide_id) REFERENCES Guides(guide_id) ON DELETE RESTRICT,
    UNIQUE KEY unique_booking_guide (booking_id, guide_id)
);

-- REVIEWS TABLE
CREATE TABLE Reviews (
    review_id INT AUTO_INCREMENT PRIMARY KEY,
    user_id INT,
    trek_id INT,
    rating INT CHECK (rating BETWEEN 1 AND 5),
    comment TEXT,
    reviewed_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES Users(user_id) ON DELETE SET NULL,
    FOREIGN KEY (trek_id) REFERENCES Treks(trek_id) ON DELETE CASCADE
);

-- PERMITS TABLE
CREATE TABLE Permits (
    permit_id INT AUTO_INCREMENT PRIMARY KEY,
    trek_id INT,
    permit_name VARCHAR(100),
    cost DECIMAL(10,2),
    issuing_authority VARCHAR(100),
    FOREIGN KEY (trek_id) REFERENCES Treks(trek_id) ON DELETE CASCADE
);

-- ============================================================
-- 2. SAMPLE DATA (expanded)
-- ============================================================

INSERT INTO Users (name, email, password_hash, nationality, contact) VALUES
('Test User', 'test@example.com', 'hashed123', 'Nepal', '9800000000'),
('Anjali Gurung', 'anjali.g@example.com', 'hashed456', 'Nepal', '9811111111'),
('John Miller', 'john.miller@example.com', 'hashed789', 'USA', '14155550111'),
('Yuki Tanaka', 'yuki.t@example.com', 'hashed321', 'Japan', '819011112222'),
('Priya Sharma', 'priya.sharma@example.com', 'hashed654', 'India', '919876543210'),
('Lukas Weber', 'lukas.weber@example.com', 'hashed987', 'Germany', '4915112345678');

INSERT INTO Treks (name, region, difficulty_level, duration_days, base_cost, max_altitude, description) VALUES
('Everest Base Camp', 'Khumbu', 'Hard', 14, 1200.00, 5364, 'Classic trek to the base of Mount Everest.'),
('Annapurna Circuit', 'Annapurna', 'Moderate', 18, 1000.00, 5416, 'A scenic circuit around the Annapurna massif.'),
('Poon Hill', 'Annapurna', 'Easy', 4, 300.00, 3210, 'Short trek famous for sunrise views.'),
('Langtang Valley', 'Langtang', 'Moderate', 7, 550.00, 3870, 'Valley trek close to Kathmandu with Tibetan-influenced culture.'),
('Upper Mustang', 'Mustang', 'Hard', 12, 1800.00, 3840, 'Restricted-area trek through the former Kingdom of Lo.'),
('Manaslu Circuit', 'Gorkha', 'Extreme', 16, 1600.00, 5106, 'Remote circuit around the eighth highest mountain in the world.');

INSERT INTO Guides (name, license_number, languages, experience_years, rating, contact) VALUES
('Ram Tamang', 'NTB-1021', 'Nepali, English', 8, 4.80, '9801111111'),
('Sita Sherpa', 'NTB-2045', 'Nepali, English, Japanese', 12, 4.95, '9802222222'),
('Dawa Sherpa', 'NTB-3067', 'Nepali, English, Mandarin', 15, 4.90, '9803333333'),
('Kamal Rai', 'NTB-4089', 'Nepali, English, Hindi', 5, 4.50, '9804444444'),
('Nima Gurung', 'NTB-5102', 'Nepali, English, German', 10, 4.70, '9805555555');

INSERT INTO Permits (trek_id, permit_name, cost, issuing_authority) VALUES
(1, 'Sagarmatha National Park Entry', 30.00, 'Dept of National Parks'),
(1, 'TIMS Card', 20.00, 'Nepal Tourism Board'),
(1, 'Khumbu Rural Municipality Permit', 20.00, 'Khumbu Pasanglhamu Rural Municipality'),
(2, 'Annapurna Conservation Permit', 30.00, 'ACAP'),
(2, 'TIMS Card', 20.00, 'Nepal Tourism Board'),
(3, 'Annapurna Conservation Permit', 30.00, 'ACAP'),
(4, 'Langtang National Park Entry', 30.00, 'Dept of National Parks'),
(5, 'Upper Mustang Restricted Area Permit', 500.00, 'Dept of Immigration'),
(5, 'Annapurna Conservation Permit', 30.00, 'ACAP'),
(6, 'Manaslu Restricted Area Permit', 100.00, 'Dept of Immigration'),
(6, 'Manaslu Conservation Area Permit', 30.00, 'MCAP');

INSERT INTO Bookings (user_id, trek_id, start_date, num_people, total_cost, status) VALUES
(1, 1, '2025-10-15', 2, 2400.00, 'Confirmed'),
(2, 3, '2025-11-01', 4, 1200.00, 'Confirmed'),
(3, 2, '2026-03-10', 1, 1000.00, 'Pending'),
(4, 5, '2026-04-05', 2, 3600.00, 'Confirmed'),
(5, 4, '2025-12-20', 3, 1650.00, 'Cancelled'),
(6, 6, '2026-09-01', 2, 3200.00, 'Pending');

INSERT INTO Booking_Guides (booking_id, guide_id) VALUES
(1, 2),
(2, 4),
(3, 1),
(4, 5),
(6, 3);

INSERT INTO Reviews (user_id, trek_id, rating, comment) VALUES
(1, 1, 5, 'Life changing experience!'),
(2, 3, 4, 'Beautiful sunrise, a bit crowded.'),
(4, 5, 5, 'Incredible landscapes, well worth the permit cost.'),
(5, 4, 3, 'Trek was cancelled due to weather, rescheduling.');

-- ============================================================
-- 3. VIEWS
-- ============================================================

-- Full booking details in one readable view
CREATE OR REPLACE VIEW View_Booking_Details AS
SELECT
    b.booking_id,
    u.name AS user_name,
    u.email,
    t.name AS trek_name,
    t.region,
    t.difficulty_level,
    b.start_date,
    b.num_people,
    b.total_cost,
    b.status,
    GROUP_CONCAT(g.name SEPARATOR ', ') AS assigned_guides
FROM Bookings b
JOIN Users u ON b.user_id = u.user_id
JOIN Treks t ON b.trek_id = t.trek_id
LEFT JOIN Booking_Guides bg ON b.booking_id = bg.booking_id
LEFT JOIN Guides g ON bg.guide_id = g.guide_id
GROUP BY b.booking_id;

-- Trek summary: average rating + total permit cost
CREATE OR REPLACE VIEW View_Trek_Summary AS
SELECT
    t.trek_id,
    t.name,
    t.region,
    t.difficulty_level,
    t.duration_days,
    t.base_cost,
    COALESCE(ROUND(AVG(r.rating), 2), 0) AS avg_rating,
    COUNT(DISTINCT r.review_id) AS num_reviews,
    COALESCE((SELECT SUM(p.cost) FROM Permits p WHERE p.trek_id = t.trek_id), 0) AS total_permit_cost
FROM Treks t
LEFT JOIN Reviews r ON t.trek_id = r.trek_id
GROUP BY t.trek_id;

-- Guide workload: how many bookings each guide is assigned to
CREATE OR REPLACE VIEW View_Guide_Workload AS
SELECT
    g.guide_id,
    g.name,
    g.rating,
    COUNT(bg.booking_id) AS total_assignments
FROM Guides g
LEFT JOIN Booking_Guides bg ON g.guide_id = bg.guide_id
GROUP BY g.guide_id;

-- ============================================================
-- 4. FUNCTIONS
-- ============================================================

DELIMITER //

-- Compute total cost for a trek given number of people
-- (base_cost * num_people, since group discounts aren't modeled yet)
CREATE FUNCTION fn_calculate_total_cost(p_trek_id INT, p_num_people INT)
RETURNS DECIMAL(10,2)
DETERMINISTIC
BEGIN
    DECLARE v_base_cost DECIMAL(10,2);
    SELECT base_cost INTO v_base_cost FROM Treks WHERE trek_id = p_trek_id;
    RETURN v_base_cost * p_num_people;
END //

-- Return total permit cost for a given trek
CREATE FUNCTION fn_total_permit_cost(p_trek_id INT)
RETURNS DECIMAL(10,2)
DETERMINISTIC
BEGIN
    DECLARE v_total DECIMAL(10,2);
    SELECT COALESCE(SUM(cost), 0) INTO v_total FROM Permits WHERE trek_id = p_trek_id;
    RETURN v_total;
END //

DELIMITER ;

-- ============================================================
-- 5. STORED PROCEDURES
-- ============================================================

DELIMITER //

-- Create a new booking, auto-calculating total_cost from Treks.base_cost
CREATE PROCEDURE sp_create_booking(
    IN p_user_id INT,
    IN p_trek_id INT,
    IN p_start_date DATE,
    IN p_num_people INT
)
BEGIN
    DECLARE v_total_cost DECIMAL(10,2);
    SET v_total_cost = fn_calculate_total_cost(p_trek_id, p_num_people);

    INSERT INTO Bookings (user_id, trek_id, start_date, num_people, total_cost, status)
    VALUES (p_user_id, p_trek_id, p_start_date, p_num_people, v_total_cost, 'Pending');

    SELECT LAST_INSERT_ID() AS new_booking_id, v_total_cost AS calculated_cost;
END //

-- Confirm a booking (Pending -> Confirmed)
CREATE PROCEDURE sp_confirm_booking(IN p_booking_id INT)
BEGIN
    UPDATE Bookings
    SET status = 'Confirmed'
    WHERE booking_id = p_booking_id AND status = 'Pending';
END //

-- Cancel a booking
CREATE PROCEDURE sp_cancel_booking(IN p_booking_id INT)
BEGIN
    UPDATE Bookings
    SET status = 'Cancelled'
    WHERE booking_id = p_booking_id AND status != 'Cancelled';
END //

-- Assign a guide to a booking, blocking duplicate assignment
CREATE PROCEDURE sp_assign_guide(
    IN p_booking_id INT,
    IN p_guide_id INT
)
BEGIN
    IF NOT EXISTS (
        SELECT 1 FROM Booking_Guides
        WHERE booking_id = p_booking_id AND guide_id = p_guide_id
    ) THEN
        INSERT INTO Booking_Guides (booking_id, guide_id) VALUES (p_booking_id, p_guide_id);
    END IF;
END //

-- Get all bookings for a given user
CREATE PROCEDURE sp_get_user_bookings(IN p_user_id INT)
BEGIN
    SELECT * FROM View_Booking_Details WHERE user_name = (
        SELECT name FROM Users WHERE user_id = p_user_id
    );
END //

DELIMITER ;

-- ============================================================
-- 6. TRIGGERS
-- ============================================================

DELIMITER //

-- Auto-fill total_cost on insert if the caller didn't supply one
CREATE TRIGGER trg_bookings_before_insert
BEFORE INSERT ON Bookings
FOR EACH ROW
BEGIN
    IF NEW.total_cost IS NULL THEN
        SET NEW.total_cost = fn_calculate_total_cost(NEW.trek_id, NEW.num_people);
    END IF;
END //

-- Prevent rating a trek the user never booked (basic integrity rule)
CREATE TRIGGER trg_reviews_before_insert
BEFORE INSERT ON Reviews
FOR EACH ROW
BEGIN
    IF NEW.user_id IS NOT NULL AND NOT EXISTS (
        SELECT 1 FROM Bookings
        WHERE user_id = NEW.user_id AND trek_id = NEW.trek_id
    ) THEN
        SIGNAL SQLSTATE '45000'
        SET MESSAGE_TEXT = 'User can only review treks they have booked.';
    END IF;
END //

DELIMITER ;

-- ============================================================
-- 7. SAMPLE USAGE / VERIFICATION QUERIES
-- ============================================================

-- Check tables
SELECT * FROM Users;
SELECT * FROM Treks;
SELECT * FROM Guides;
SELECT * FROM Bookings;
SELECT * FROM Booking_Guides;
SELECT * FROM Reviews;
SELECT * FROM Permits;

-- Check views
SELECT * FROM View_Booking_Details;
SELECT * FROM View_Trek_Summary;
SELECT * FROM View_Guide_Workload;

-- Check functions
SELECT fn_calculate_total_cost(1, 3) AS example_cost;
SELECT fn_total_permit_cost(1) AS example_permit_total;

-- Check stored procedures
CALL sp_create_booking(3, 4, '2026-05-01', 2);
CALL sp_confirm_booking(7);
CALL sp_assign_guide(7, 1);
CALL sp_get_user_bookings(3);

-- This should fail due to trg_reviews_before_insert (user 6 never booked trek 1)
-- INSERT INTO Reviews (user_id, trek_id, rating, comment) VALUES (6, 1, 5, 'Should fail');
