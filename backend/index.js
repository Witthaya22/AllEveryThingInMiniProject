// ========================================
// POS SYSTEM API - Express.js (Complete)
// ========================================

require('dotenv').config();

const express = require('express');
const mysql = require('mysql2/promise');
const cors = require('cors');
const bodyParser = require('body-parser');

const app = express();
const PORT = Number(process.env.PORT || 3000);

// ---------- Middleware ----------
app.use(cors());
app.use(bodyParser.json({ limit: '2mb' }));
app.use(bodyParser.urlencoded({ extended: true }));

// ---------- DB Config ----------
const dbConfig = {
  host: process.env.DB_HOST || 'localhost',
  port: Number(process.env.DB_PORT || 3306),
  user: process.env.DB_USER || 'root',
  password: process.env.DB_PASSWORD ?? '',
  database: process.env.DB_NAME || 'pos_system',
  waitForConnections: true,
  connectionLimit: Number(process.env.DB_POOL_LIMIT || 10),
  queueLimit: 0,
  timezone: process.env.DB_TIMEZONE || '+07:00',
  supportBigNumbers: true,
  bigNumberStrings: false,
  decimalNumbers: true,
};

const pool = mysql.createPool(dbConfig);

// ---------- Startup DB Test ----------
(async () => {
  try {
    const conn = await pool.getConnection();
    await conn.query('SELECT 1');
    conn.release();
    console.log('✓ Database connected successfully');
    console.log(`→ Host: ${dbConfig.host}:${dbConfig.port}`);
    console.log(`→ User: ${dbConfig.user}`);
    console.log(`→ DB:   ${dbConfig.database}`);
    console.log(`→ Password set? ${dbConfig.password ? 'YES' : 'NO'}`);
  } catch (err) {
    console.error('✗ Database connection failed:', err);
  }
})();

// ---------- Health ----------
app.get('/health/db', async (_req, res) => {
  try {
    const [rows] = await pool.query('SELECT 1 AS ok');
    res.json({ ok: true, rows });
  } catch (error) {
    res.status(500).json({ ok: false, error: error.message });
  }
});

// ========================================
// AUTHENTICATION
// ========================================
// C++ client: POST /api/login
app.post('/api/login', async (req, res) => {
  try {
    const { username, password } = req.body ?? {};
    if (!username || !password) {
      return res.status(400).json({ success: false, message: 'Username and password are required' });
    }

    // NOTE: ตอนนี้ใช้รหัสผ่าน plain-text ให้เข้ากันกับฐานข้อมูลตัวอย่าง
    const [users] = await pool.query(
      `SELECT user_id, username, role, full_name, status 
       FROM users 
       WHERE username = ? AND password = ? AND status = 'Active'`,
      [username, password]
    );

    if (users.length === 0) {
      return res.status(401).json({ success: false, message: 'Invalid username or password' });
    }

    await pool.query('UPDATE users SET last_login = NOW() WHERE user_id = ?', [users[0].user_id]);

    res.json({ success: true, message: 'Login successful', user: users[0] });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// ========================================
// USERS
// ========================================
// C++ client: GET /api/users (ใช้ในบางหน้ารวม)
app.get('/api/users', async (_req, res) => {
  try {
    const [users] = await pool.query(
      `SELECT user_id, username, role, full_name, email, phone, status, created_at
       FROM users`
    );
    res.json({ success: true, data: users });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// ========================================
// PRODUCTS
// ========================================
// C++ client: GET /api/products
app.get('/api/products', async (_req, res) => {
  try {
    const [products] = await pool.query('SELECT * FROM view_products');
    res.json({ success: true, data: products });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: GET /api/products/:id
app.get('/api/products/:id', async (req, res) => {
  try {
    const [rows] = await pool.query('SELECT * FROM view_products WHERE product_id = ?', [req.params.id]);
    if (rows.length === 0) return res.status(404).json({ success: false, message: 'Product not found' });
    res.json({ success: true, data: rows[0] });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: GET /api/products/search/:keyword
app.get('/api/products/search/:keyword', async (req, res) => {
  try {
    const like = `%${req.params.keyword}%`;
    const [rows] = await pool.query(
      `SELECT * FROM view_products 
       WHERE product_code LIKE ? OR product_name LIKE ?`,
      [like, like]
    );
    res.json({ success: true, data: rows });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: GET /api/products/advanced-search?category_id=&min_price=&max_price=
// app.get('/api/products/advanced-search', async (req, res) => {
//   try {
//     const { category_id, min_price, max_price } = req.query;

//     let sql = 'SELECT * FROM view_products WHERE 1=1';
//     const params = [];

//     if (category_id) {
//       sql += ' AND category_id = ?';
//       params.push(Number(category_id));
//     }
//     if (min_price) {
//       sql += ' AND price >= ?';
//       params.push(Number(min_price));
//     }
//     if (max_price) {
//       sql += ' AND price <= ?';
//       params.push(Number(max_price));
//     }

//     sql += ' ORDER BY product_name';

//     const [rows] = await pool.query(sql, params);
//     res.json({ success: true, data: rows });
//   } catch (error) {
//     res.status(500).json({ success: false, message: error.message });
//   }
// });

app.get('/api/products/advanced-search', async (req, res) => {
  try {
    const { category_id, min_price, max_price } = req.query;

    let sql = `
      SELECT 
        p.product_id, p.product_code, p.product_name,
        p.category_id, c.category_name,
        p.price, p.stock, p.min_stock, p.unit, p.status,
        CASE WHEN p.stock <= p.min_stock THEN 'Low Stock' ELSE 'OK' END AS stock_status
      FROM products p
      LEFT JOIN categories c ON p.category_id = c.category_id
      WHERE 1=1`;
    const params = [];

    if (category_id) { sql += ' AND p.category_id = ?'; params.push(Number(category_id)); }
    if (min_price)   { sql += ' AND p.price >= ?';      params.push(Number(min_price)); }
    if (max_price)   { sql += ' AND p.price <= ?';      params.push(Number(max_price)); }

    sql += ' ORDER BY p.product_name';

    const [rows] = await pool.query(sql, params);
    res.json({ success: true, data: rows });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});


// Alias: POST /api/products/search/advanced  (body: { category_id, min_price, max_price })
app.post('/api/products/search/advanced', async (req, res) => {
  try {
    const { category_id, min_price, max_price } = req.body ?? {};

    let sql = `
      SELECT 
        p.product_id, p.product_code, p.product_name,
        p.category_id, c.category_name,
        p.price, p.stock, p.min_stock, p.unit, p.status,
        CASE WHEN p.stock <= p.min_stock THEN 'Low Stock' ELSE 'OK' END AS stock_status
      FROM products p
      LEFT JOIN categories c ON p.category_id = c.category_id
      WHERE 1=1`;
    const params = [];

    if (category_id) { sql += ' AND p.category_id = ?'; params.push(Number(category_id)); }
    if (min_price)   { sql += ' AND p.price >= ?';      params.push(Number(min_price)); }
    if (max_price)   { sql += ' AND p.price <= ?';      params.push(Number(max_price)); }

    sql += ' ORDER BY p.product_name';

    const [rows] = await pool.query(sql, params);
    res.json({ success: true, data: rows });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});


// GET /api/sales/reports/summary/daily-items?date=YYYY-MM-DD
// คืน: [{ product_code, product_name, total_qty, total_revenue, sale_date }]
app.get('/api/sales/reports/summary/daily-items', async (req, res) => {
  try {
    const date = req.query.date; // YYYY-MM-DD
    if (!date) return res.status(400).json({ success: false, message: 'date is required (YYYY-MM-DD)' });

    const [rows] = await pool.query(
      `SELECT 
         p.product_code,
         p.product_name,
         SUM(si.quantity)           AS total_qty,
         SUM(si.subtotal)           AS total_revenue,
         s.sale_date
       FROM sale_items si
       JOIN products p ON p.product_id = si.product_id
       JOIN sales s    ON s.sale_id    = si.sale_id
       WHERE s.sale_date = ?
       GROUP BY p.product_id, s.sale_date
       ORDER BY total_qty DESC, p.product_name ASC`,
      [date]
    );
    res.json({ success: true, data: rows });
  } catch (e) {
    res.status(500).json({ success: false, message: e.message });
  }
});



// GET /api/sales/reports/summary/daily
// คืน: [{ sale_date, total_transactions, total_qty, total_revenue }]
app.get('/api/sales/reports/summary/daily', async (_req, res) => {
  try {
    const [rows] = await pool.query(
      `SELECT 
         s.sale_date,
         COUNT(DISTINCT s.sale_id)               AS total_transactions,
         COALESCE(SUM(si.quantity), 0)           AS total_qty,
         COALESCE(SUM(s.total_amount), 0)        AS total_revenue
       FROM sales s
       LEFT JOIN sale_items si ON si.sale_id = s.sale_id
       GROUP BY s.sale_date
       ORDER BY s.sale_date DESC`
    );
    res.json({ success: true, data: rows });
  } catch (e) {
    res.status(500).json({ success: false, message: e.message });
  }
});


// C++ client: POST /api/products
app.post('/api/products', async (req, res) => {
  try {
    const {
      product_code, product_name, category_id,
      price, stock, min_stock, unit, description
    } = req.body ?? {};

    if (!product_code || !product_name || price == null || stock == null) {
      return res.status(400).json({ success: false, message: 'Missing required fields' });
    }

    const [result] = await pool.query(
      `INSERT INTO products
       (product_code, product_name, category_id, price, stock, min_stock, unit, description)
       VALUES (?, ?, ?, ?, ?, ?, ?, ?)`,
      [product_code, product_name, category_id || null, price, stock, min_stock || 5, unit || 'pcs', description || null]
    );

    res.json({ success: true, message: 'Product added successfully', product_id: result.insertId });
  } catch (error) {
    if (error.code === 'ER_DUP_ENTRY') {
      return res.status(400).json({ success: false, message: 'Product code already exists' });
    }
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: PUT /api/products/:id
app.put('/api/products/:id', async (req, res) => {
  try {
    const {
      product_name, category_id, price, stock, min_stock, unit, description
    } = req.body ?? {};

    const [result] = await pool.query(
      `UPDATE products
         SET product_name = ?,
             category_id  = ?,
             price        = ?,
             stock        = ?,
             min_stock    = ?,
             unit         = ?,
             description  = ?
       WHERE product_id = ?`,
      [
        product_name, category_id || null, price, stock,
        min_stock, unit, description, req.params.id
      ]
    );

    if (result.affectedRows === 0) {
      return res.status(404).json({ success: false, message: 'Product not found' });
    }

    res.json({ success: true, message: 'Product updated successfully' });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: DELETE /api/products/:id
app.delete('/api/products/:id', async (req, res) => {
  try {
    const [result] = await pool.query('DELETE FROM products WHERE product_id = ?', [req.params.id]);
    if (result.affectedRows === 0) {
      return res.status(404).json({ success: false, message: 'Product not found' });
    }
    res.json({ success: true, message: 'Product deleted successfully' });
  } catch (error) {
    // ถ้าลบแล้วติด FK constraint ให้ส่งข้อความชัดเจน
    if (error.code === 'ER_ROW_IS_REFERENCED_2') {
      return res.status(400).json({ success: false, message: 'Cannot delete product with related records' });
    }
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: GET /api/products/reports/low-stock
app.get('/api/products/reports/low-stock', async (_req, res) => {
  try {
    const [rows] = await pool.query('SELECT * FROM view_low_stock');
    res.json({ success: true, data: rows });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// ========================================
// CATEGORIES
// ========================================
// C++ client: GET /api/categories
app.get('/api/categories', async (_req, res) => {
  try {
    const [rows] = await pool.query('SELECT * FROM categories ORDER BY category_name');
    res.json({ success: true, data: rows });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// ========================================
// SALES
// ========================================
// C++ client: POST /api/sales
app.post('/api/sales', async (req, res) => {
  const connection = await pool.getConnection();
  try {
    await connection.beginTransaction();

    const { user_id, items, payment_method, customer_name, notes } = req.body ?? {};
    if (!user_id || !Array.isArray(items) || items.length === 0) {
      throw new Error('user_id and items are required');
    }

    let total_amount = 0;
    for (const it of items) {
      total_amount += Number(it.quantity) * Number(it.unit_price);
    }

    const [saleResult] = await connection.query(
      `INSERT INTO sales (sale_date, sale_time, user_id, total_amount, payment_method, customer_name, notes)
       VALUES (CURDATE(), CURTIME(), ?, ?, ?, ?, ?)`,
      [user_id, total_amount, payment_method || 'Cash', customer_name || null, notes || null]
    );
    const sale_id = saleResult.insertId;

    for (const it of items) {
      // เช็คสต็อก
      const [prod] = await connection.query('SELECT stock FROM products WHERE product_id = ?', [it.product_id]);
      if (prod.length === 0) throw new Error(`Product ID ${it.product_id} not found`);
      if (Number(prod[0].stock) < Number(it.quantity)) {
        throw new Error(`Insufficient stock for product ID ${it.product_id}`);
      }

      const subtotal = Number(it.quantity) * Number(it.unit_price);

      await connection.query(
        `INSERT INTO sale_items (sale_id, product_id, quantity, unit_price, subtotal)
         VALUES (?, ?, ?, ?, ?)`,
        [sale_id, it.product_id, it.quantity, it.unit_price, subtotal]
      );

      await connection.query('UPDATE products SET stock = stock - ? WHERE product_id = ?', [
        it.quantity, it.product_id,
      ]);

      await connection.query(
        `INSERT INTO stock_movements (product_id, movement_type, quantity, reference_type, reference_id, user_id)
         VALUES (?, 'OUT', ?, 'SALE', ?, ?)`,
        [it.product_id, it.quantity, sale_id, user_id]
      );
    }

    await connection.commit();
    res.json({ success: true, message: 'Sale completed successfully', sale_id, total_amount });
  } catch (error) {
    await connection.rollback();
    res.status(500).json({ success: false, message: error.message });
  } finally {
    connection.release();
  }
});

// C++ client: GET /api/sales
app.get('/api/sales', async (_req, res) => {
  try {
    const [rows] = await pool.query(
      'SELECT * FROM view_sales_summary ORDER BY sale_date DESC, sale_time DESC'
    );
    res.json({ success: true, data: rows });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: GET /api/sales/:id
app.get('/api/sales/:id', async (req, res) => {
  try {
    const [sales] = await pool.query('SELECT * FROM view_sales_summary WHERE sale_id = ?', [req.params.id]);
    if (sales.length === 0) return res.status(404).json({ success: false, message: 'Sale not found' });

    const [items] = await pool.query(
      `SELECT si.*, p.product_name, p.product_code
       FROM sale_items si
       JOIN products p ON si.product_id = p.product_id
       WHERE si.sale_id = ?`,
      [req.params.id]
    );

    res.json({ success: true, data: { sale: sales[0], items } });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: GET /api/sales/reports/daily/:date
app.get('/api/sales/reports/daily/:date', async (req, res) => {
  try {
    const date = req.params.date; // YYYY-MM-DD
    const [sales] = await pool.query(
      `SELECT * FROM view_sales_summary WHERE sale_date = ? ORDER BY sale_time DESC`,
      [date]
    );
    const [summary] = await pool.query(
      `SELECT COUNT(*) AS total_transactions, COALESCE(SUM(total_amount),0) AS total_revenue
       FROM sales WHERE sale_date = ?`,
      [date]
    );

    res.json({ success: true, data: { sales, summary: summary[0] } });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: GET /api/sales/reports/monthly/:year/:month
app.get('/api/sales/reports/monthly/:year/:month', async (req, res) => {
  try {
    const year = String(req.params.year);
    const month = String(req.params.month).padStart(2, '0');
    const pattern = `${year}-${month}%`;

    const [sales] = await pool.query(
      `SELECT * FROM view_sales_summary WHERE sale_date LIKE ? ORDER BY sale_date DESC, sale_time DESC`,
      [pattern]
    );
    const [summary] = await pool.query(
      `SELECT COUNT(*) AS total_transactions, COALESCE(SUM(total_amount),0) AS total_revenue
       FROM sales WHERE sale_date LIKE ?`,
      [pattern]
    );

    res.json({ success: true, data: { sales, summary: summary[0] } });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// C++ client: GET /api/sales/reports/total
app.get('/api/sales/reports/total', async (_req, res) => {
  try {
    const [summary] = await pool.query(
      `SELECT COUNT(*) AS total_transactions,
              COALESCE(SUM(total_amount),0) AS total_revenue,
              COALESCE(AVG(total_amount),0) AS avg_transaction
       FROM sales`
    );
    res.json({ success: true, data: summary[0] });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// ========================================
// DASHBOARD
// ========================================
// C++ client: GET /api/dashboard
app.get('/api/dashboard', async (_req, res) => {
  try {
    const [todaySales] = await pool.query(
      `SELECT COUNT(*) AS transactions, COALESCE(SUM(total_amount),0) AS revenue
       FROM sales WHERE sale_date = CURDATE()`
    );
    const [lowStock] = await pool.query(
      `SELECT COUNT(*) AS count FROM products WHERE stock <= min_stock`
    );
    const [totalProducts] = await pool.query(
      `SELECT COUNT(*) AS count FROM products WHERE status = 'Active'`
    );
    const [topProducts] = await pool.query(
      `SELECT p.product_name, SUM(si.quantity) AS sold
       FROM sale_items si
       JOIN products p ON si.product_id = p.product_id
       JOIN sales s ON s.sale_id = si.sale_id
       WHERE s.sale_date = CURDATE()
       GROUP BY si.product_id
       ORDER BY sold DESC
       LIMIT 5`
    );

    res.json({
      success: true,
      data: {
        today_sales: todaySales[0],
        low_stock_count: lowStock[0].count,
        total_products: totalProducts[0].count,
        top_products: topProducts,
      },
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// ---------- Start ----------
const server = app.listen(PORT, () => {
  console.log(`
╔════════════════════════════════════════╗
║     POS SYSTEM API SERVER RUNNING      ║
║        http://localhost:${PORT}         ║
╚════════════════════════════════════════╝
  `);
});

// ---------- Graceful Shutdown ----------
process.on('SIGINT', async () => {
  console.log('Shutting down...');
  try {
    await pool.end();
  } finally {
    server.close(() => process.exit(0));
  }
});

process.on('unhandledRejection', (err) => {
  console.error('Unhandled Rejection:', err);
});
