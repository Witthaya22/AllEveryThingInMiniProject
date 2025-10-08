-- ========================================
-- POS SYSTEM DATABASE
-- Point of Sale Management System
-- ========================================

-- Create Database
CREATE DATABASE IF NOT EXISTS pos_system;
USE pos_system;

-- ========================================
-- TABLE: users
-- Store user accounts and roles
-- ========================================
CREATE TABLE users (
    user_id INT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(50) UNIQUE NOT NULL,
    password VARCHAR(255) NOT NULL,
    role ENUM('Admin', 'Cashier') NOT NULL,
    full_name VARCHAR(100),
    email VARCHAR(100),
    phone VARCHAR(20),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    last_login TIMESTAMP NULL,
    status ENUM('Active', 'Inactive') DEFAULT 'Active'
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ========================================
-- TABLE: categories
-- Product categories
-- ========================================
CREATE TABLE categories (
    category_id INT PRIMARY KEY AUTO_INCREMENT,
    category_name VARCHAR(100) NOT NULL,
    description TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ========================================
-- TABLE: products
-- Store product information
-- ========================================
CREATE TABLE products (
    product_id INT PRIMARY KEY AUTO_INCREMENT,
    product_code VARCHAR(50) UNIQUE NOT NULL,
    product_name VARCHAR(200) NOT NULL,
    category_id INT,
    price DECIMAL(10, 2) NOT NULL,
    stock INT NOT NULL DEFAULT 0,
    min_stock INT NOT NULL DEFAULT 5,
    unit VARCHAR(20) DEFAULT 'pcs',
    description TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    status ENUM('Active', 'Inactive') DEFAULT 'Active',
    FOREIGN KEY (category_id) REFERENCES categories(category_id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ========================================
-- TABLE: sales
-- Store sales transactions
-- ========================================
CREATE TABLE sales (
    sale_id INT PRIMARY KEY AUTO_INCREMENT,
    sale_date DATE NOT NULL,
    sale_time TIME NOT NULL,
    user_id INT NOT NULL,
    total_amount DECIMAL(10, 2) NOT NULL,
    payment_method ENUM('Cash', 'Card', 'Transfer') DEFAULT 'Cash',
    customer_name VARCHAR(100),
    notes TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(user_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ========================================
-- TABLE: sale_items
-- Store individual items in each sale
-- ========================================
CREATE TABLE sale_items (
    sale_item_id INT PRIMARY KEY AUTO_INCREMENT,
    sale_id INT NOT NULL,
    product_id INT NOT NULL,
    quantity INT NOT NULL,
    unit_price DECIMAL(10, 2) NOT NULL,
    subtotal DECIMAL(10, 2) NOT NULL,
    discount DECIMAL(10, 2) DEFAULT 0,
    FOREIGN KEY (sale_id) REFERENCES sales(sale_id) ON DELETE CASCADE,
    FOREIGN KEY (product_id) REFERENCES products(product_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ========================================
-- TABLE: stock_movements
-- Track all stock changes
-- ========================================
CREATE TABLE stock_movements (
    movement_id INT PRIMARY KEY AUTO_INCREMENT,
    product_id INT NOT NULL,
    movement_type ENUM('IN', 'OUT', 'ADJUST') NOT NULL,
    quantity INT NOT NULL,
    reference_type VARCHAR(50),
    reference_id INT,
    notes TEXT,
    user_id INT,
    movement_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (product_id) REFERENCES products(product_id),
    FOREIGN KEY (user_id) REFERENCES users(user_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ========================================
-- INSERT SAMPLE DATA
-- ========================================

-- Insert Users
INSERT INTO users (username, password, role, full_name, email, phone, status) VALUES
('admin', 'admin123', 'Admin', 'System Administrator', 'admin@possystem.com', '081-234-5678', 'Active'),
('cashier', 'cash123', 'Cashier', 'John Doe', 'john@possystem.com', '082-345-6789', 'Active'),
('cashier2', 'cash456', 'Cashier', 'Jane Smith', 'jane@possystem.com', '083-456-7890', 'Active'),
('manager', 'mgr123', 'Admin', 'Mike Johnson', 'mike@possystem.com', '084-567-8901', 'Active'),
('staff', 'staff123', 'Cashier', 'Sarah Williams', 'sarah@possystem.com', '085-678-9012', 'Active');

-- Insert Categories
INSERT INTO categories (category_name, description) VALUES
('Electronics', 'Electronic devices and accessories'),
('Food & Beverage', 'Food and drink products'),
('Clothing', 'Apparel and fashion items'),
('Home & Garden', 'Home improvement and garden supplies'),
('Sports & Outdoors', 'Sports equipment and outdoor gear');

-- Insert Products
INSERT INTO products (product_code, product_name, category_id, price, stock, min_stock, unit, description, status) VALUES
-- Electronics
('ELEC001', 'Wireless Mouse', 1, 299.00, 50, 10, 'pcs', 'Ergonomic wireless mouse with USB receiver', 'Active'),
('ELEC002', 'USB Keyboard', 1, 499.00, 35, 8, 'pcs', 'Mechanical gaming keyboard with RGB', 'Active'),
('ELEC003', 'HDMI Cable 2m', 1, 150.00, 100, 20, 'pcs', 'High-speed HDMI cable 2 meters', 'Active'),
('ELEC004', 'Power Bank 20000mAh', 1, 890.00, 25, 5, 'pcs', 'Fast charging power bank', 'Active'),
('ELEC005', 'Bluetooth Speaker', 1, 1290.00, 15, 3, 'pcs', 'Portable waterproof speaker', 'Active'),

-- Food & Beverage
('FOOD001', 'Instant Coffee Box', 2, 125.00, 80, 15, 'box', '3-in-1 instant coffee 20 sachets', 'Active'),
('FOOD002', 'Green Tea 100g', 2, 89.00, 60, 12, 'pack', 'Premium green tea leaves', 'Active'),
('FOOD003', 'Chocolate Bar', 2, 35.00, 150, 30, 'pcs', 'Milk chocolate 50g', 'Active'),
('FOOD004', 'Energy Drink', 2, 45.00, 200, 40, 'can', '250ml energy drink', 'Active'),
('FOOD005', 'Potato Chips', 2, 25.00, 120, 25, 'pack', 'Original flavor 60g', 'Active'),

-- Clothing
('CLTH001', 'Cotton T-Shirt', 3, 299.00, 45, 10, 'pcs', 'Unisex cotton t-shirt various sizes', 'Active'),
('CLTH002', 'Denim Jeans', 3, 890.00, 30, 8, 'pcs', 'Classic blue denim jeans', 'Active'),
('CLTH003', 'Sports Socks', 3, 79.00, 100, 20, 'pair', '3-pack athletic socks', 'Active'),
('CLTH004', 'Baseball Cap', 3, 250.00, 40, 8, 'pcs', 'Adjustable baseball cap', 'Active'),
('CLTH005', 'Hoodie', 3, 690.00, 25, 5, 'pcs', 'Fleece pullover hoodie', 'Active'),

-- Home & Garden
('HOME001', 'LED Desk Lamp', 4, 450.00, 35, 8, 'pcs', 'Adjustable LED desk lamp', 'Active'),
('HOME002', 'Plant Pot Set', 4, 199.00, 50, 10, 'set', 'Ceramic plant pots 3-piece set', 'Active'),
('HOME003', 'Storage Box', 4, 150.00, 60, 12, 'pcs', 'Plastic storage container 20L', 'Active'),
('HOME004', 'Wall Clock', 4, 350.00, 20, 5, 'pcs', 'Modern wall clock 30cm', 'Active'),
('HOME005', 'Door Mat', 4, 180.00, 40, 8, 'pcs', 'Anti-slip entrance mat', 'Active'),

-- Sports & Outdoors
('SPRT001', 'Yoga Mat', 5, 490.00, 30, 6, 'pcs', 'Non-slip exercise mat 6mm', 'Active'),
('SPRT002', 'Water Bottle 1L', 5, 150.00, 80, 15, 'pcs', 'BPA-free sports water bottle', 'Active'),
('SPRT003', 'Resistance Bands', 5, 350.00, 25, 5, 'set', 'Set of 5 resistance bands', 'Active'),
('SPRT004', 'Jump Rope', 5, 120.00, 50, 10, 'pcs', 'Speed jump rope with counter', 'Active'),
('SPRT005', 'Tennis Ball Set', 5, 180.00, 40, 8, 'set', '3 tennis balls per set', 'Active');

-- Insert Sample Sales (5 transactions)
INSERT INTO sales (sale_date, sale_time, user_id, total_amount, payment_method, customer_name) VALUES
('2025-01-08', '10:30:00', 2, 1089.00, 'Cash', 'Walk-in Customer'),
('2025-01-08', '11:45:00', 2, 649.00, 'Card', 'Maria Garcia'),
('2025-01-08', '13:20:00', 3, 925.00, 'Cash', 'Robert Chen'),
('2025-01-08', '14:15:00', 5, 1790.00, 'Transfer', 'Lisa Anderson'),
('2025-01-08', '15:50:00', 2, 540.00, 'Cash', 'David Brown');

-- Insert Sale Items for each transaction
-- Sale 1: Electronics items
INSERT INTO sale_items (sale_id, product_id, quantity, unit_price, subtotal) VALUES
(1, 1, 2, 299.00, 598.00),  -- 2x Wireless Mouse
(1, 3, 1, 150.00, 150.00),  -- 1x HDMI Cable
(1, 8, 1, 35.00, 35.00),    -- 1x Chocolate Bar
(1, 9, 2, 45.00, 90.00),    -- 2x Energy Drink
(1, 10, 3, 25.00, 75.00);   -- 3x Potato Chips

-- Sale 2: Mixed items
INSERT INTO sale_items (sale_id, product_id, quantity, unit_price, subtotal) VALUES
(2, 11, 1, 299.00, 299.00), -- 1x Cotton T-Shirt
(2, 13, 2, 79.00, 158.00),  -- 2x Sports Socks
(3, 6, 1, 125.00, 125.00),  -- 1x Instant Coffee
(3, 7, 1, 89.00, 89.00);    -- 1x Green Tea

-- Sale 3: Home & Sports
INSERT INTO sale_items (sale_id, product_id, quantity, unit_price, subtotal) VALUES
(3, 16, 1, 450.00, 450.00), -- 1x LED Desk Lamp
(3, 21, 1, 490.00, 490.00); -- 1x Yoga Mat

-- Sale 4: Clothing & Electronics
INSERT INTO sale_items (sale_id, product_id, quantity, unit_price, subtotal) VALUES
(4, 2, 1, 499.00, 499.00),  -- 1x USB Keyboard
(4, 5, 1, 1290.00, 1290.00); -- 1x Bluetooth Speaker

-- Sale 5: Food & Beverage
INSERT INTO sale_items (sale_id, product_id, quantity, unit_price, subtotal) VALUES
(5, 6, 2, 125.00, 250.00),  -- 2x Instant Coffee
(5, 8, 5, 35.00, 175.00),   -- 5x Chocolate Bar
(5, 9, 1, 45.00, 45.00),    -- 1x Energy Drink
(5, 10, 3, 25.00, 75.00);   -- 3x Potato Chips

-- Insert Stock Movements (record sales)
INSERT INTO stock_movements (product_id, movement_type, quantity, reference_type, reference_id, user_id) VALUES
-- From Sale 1
(1, 'OUT', 2, 'SALE', 1, 2),
(3, 'OUT', 1, 'SALE', 1, 2),
(8, 'OUT', 1, 'SALE', 1, 2),
(9, 'OUT', 2, 'SALE', 1, 2),
(10, 'OUT', 3, 'SALE', 1, 2),
-- From Sale 2
(11, 'OUT', 1, 'SALE', 2, 2),
(13, 'OUT', 2, 'SALE', 2, 2),
(6, 'OUT', 1, 'SALE', 2, 2),
(7, 'OUT', 1, 'SALE', 2, 2),
-- From Sale 3
(16, 'OUT', 1, 'SALE', 3, 3),
(21, 'OUT', 1, 'SALE', 3, 3),
-- From Sale 4
(2, 'OUT', 1, 'SALE', 4, 5),
(5, 'OUT', 1, 'SALE', 4, 5),
-- From Sale 5
(6, 'OUT', 2, 'SALE', 5, 2),
(8, 'OUT', 5, 'SALE', 5, 2),
(9, 'OUT', 1, 'SALE', 5, 2),
(10, 'OUT', 3, 'SALE', 5, 2);

-- Update stock after sales (reflect actual stock)
UPDATE products SET stock = stock - 2 WHERE product_id = 1;
UPDATE products SET stock = stock - 1 WHERE product_id = 2;
UPDATE products SET stock = stock - 1 WHERE product_id = 3;
UPDATE products SET stock = stock - 1 WHERE product_id = 5;
UPDATE products SET stock = stock - 3 WHERE product_id = 6;
UPDATE products SET stock = stock - 1 WHERE product_id = 7;
UPDATE products SET stock = stock - 6 WHERE product_id = 8;
UPDATE products SET stock = stock - 3 WHERE product_id = 9;
UPDATE products SET stock = stock - 6 WHERE product_id = 10;
UPDATE products SET stock = stock - 1 WHERE product_id = 11;
UPDATE products SET stock = stock - 2 WHERE product_id = 13;
UPDATE products SET stock = stock - 1 WHERE product_id = 16;
UPDATE products SET stock = stock - 1 WHERE product_id = 21;

-- ========================================
-- USEFUL QUERIES
-- ========================================

-- View all products with category names
CREATE VIEW view_products AS
SELECT 
    p.product_id,
    p.product_code,
    p.product_name,
    c.category_name,
    p.price,
    p.stock,
    p.min_stock,
    p.unit,
    p.status,
    CASE 
        WHEN p.stock <= p.min_stock THEN 'Low Stock'
        ELSE 'OK'
    END AS stock_status
FROM products p
LEFT JOIN categories c ON p.category_id = c.category_id;

-- View sales with details
CREATE VIEW view_sales_summary AS
SELECT 
    s.sale_id,
    s.sale_date,
    s.sale_time,
    u.full_name AS cashier_name,
    s.total_amount,
    s.payment_method,
    s.customer_name,
    COUNT(si.sale_item_id) AS total_items
FROM sales s
LEFT JOIN users u ON s.user_id = u.user_id
LEFT JOIN sale_items si ON s.sale_id = si.sale_id
GROUP BY s.sale_id;

-- Daily sales report
CREATE VIEW view_daily_sales AS
SELECT 
    sale_date,
    COUNT(sale_id) AS total_transactions,
    SUM(total_amount) AS daily_revenue,
    AVG(total_amount) AS avg_transaction
FROM sales
GROUP BY sale_date
ORDER BY sale_date DESC;

-- Low stock products
CREATE VIEW view_low_stock AS
SELECT 
    product_code,
    product_name,
    stock,
    min_stock,
    (min_stock - stock) AS reorder_qty
FROM products
WHERE stock <= min_stock
ORDER BY stock ASC;

-- Top selling products
CREATE VIEW view_top_products AS
SELECT 
    p.product_code,
    p.product_name,
    SUM(si.quantity) AS total_sold,
    SUM(si.subtotal) AS total_revenue
FROM sale_items si
JOIN products p ON si.product_id = p.product_id
GROUP BY p.product_id
ORDER BY total_sold DESC;

-- ========================================
-- SAMPLE QUERIES TO RUN
-- ========================================

-- Check all products
-- SELECT * FROM view_products;

-- Check low stock products
-- SELECT * FROM view_low_stock;

-- Daily sales summary
-- SELECT * FROM view_daily_sales;

-- Top selling products
-- SELECT * FROM view_top_products LIMIT 10;

-- Sales by cashier
-- SELECT u.full_name, COUNT(s.sale_id) AS total_sales, SUM(s.total_amount) AS total_revenue
-- FROM sales s
-- JOIN users u ON s.user_id = u.user_id
-- GROUP BY u.user_id;

-- Monthly revenue
-- SELECT 
--     DATE_FORMAT(sale_date, '%Y-%m') AS month,
--     COUNT(sale_id) AS transactions,
--     SUM(total_amount) AS revenue
-- FROM sales
-- GROUP BY DATE_FORMAT(sale_date, '%Y-%m')
-- ORDER BY month DESC;