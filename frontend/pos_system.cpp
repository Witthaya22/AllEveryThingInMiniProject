#include <iostream>
#include <string>
#include <iomanip>
#include <curl/curl.h>
#include <json/json.h>
#include <vector>
#include <limits>

using namespace std;

// Global Variables
string API_URL = "http://localhost:3000/api";
string currentUsername;
string currentRole;
int currentUserId;

// ===== Helper Functions =====

void clearScreen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void pause() {
    cout << "\n\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void clearInputBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Callback function for CURL to write response
size_t WriteCallback(void* contents, size_t size, size_t nmemb, string* userp) {
    userp->append((char*)contents, size * nmemb);
    return size * nmemb;
}

// ===== HTTP Request Functions =====

string httpGet(const string& endpoint) {
    CURL* curl;
    CURLcode res;
    string readBuffer;

    curl = curl_easy_init();
    if(curl) {
        string url = API_URL + endpoint;
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        
        if(res != CURLE_OK) {
            cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << endl;
            return "";
        }
    }
    return readBuffer;
}

string httpPost(const string& endpoint, const string& jsonData) {
    CURL* curl;
    CURLcode res;
    string readBuffer;
    struct curl_slist* headers = NULL;

    curl = curl_easy_init();
    if(curl) {
        string url = API_URL + endpoint;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonData.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        res = curl_easy_perform(curl);
        
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        
        if(res != CURLE_OK) {
            cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << endl;
            return "";
        }
    }
    return readBuffer;
}

string httpPut(const string& endpoint, const string& jsonData) {
    CURL* curl;
    CURLcode res;
    string readBuffer;
    struct curl_slist* headers = NULL;

    curl = curl_easy_init();
    if(curl) {
        string url = API_URL + endpoint;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PUT");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonData.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        res = curl_easy_perform(curl);
        
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        
        if(res != CURLE_OK) {
            cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << endl;
            return "";
        }
    }
    return readBuffer;
}

string httpDelete(const string& endpoint) {
    CURL* curl;
    CURLcode res;
    string readBuffer;

    curl = curl_easy_init();
    if(curl) {
        string url = API_URL + endpoint;
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "DELETE");
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        
        if(res != CURLE_OK) {
            cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << endl;
            return "";
        }
    }
    return readBuffer;
}

// ===== Login System =====

bool login() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║        POS SYSTEM - MANAGEMENT         ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    string username, password;
    cout << "Username: ";
    cin >> username;
    cout << "Password: ";
    cin >> password;
    
    Json::Value jsonData;
    jsonData["username"] = username;
    jsonData["password"] = password;
    
    Json::StreamWriterBuilder builder;
    string jsonString = Json::writeString(builder, jsonData);
    
    string response = httpPost("/login", jsonString);
    
    if (response.empty()) {
        cout << "\n❌ Connection error! Please check if API server is running.\n";
        pause();
        return false;
    }
    
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (!Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        cout << "\n❌ Error parsing response!\n";
        pause();
        return false;
    }
    
    if (jsonResponse["success"].asBool()) {
        currentUserId = jsonResponse["user"]["user_id"].asInt();
        currentUsername = jsonResponse["user"]["username"].asString();
        currentRole = jsonResponse["user"]["role"].asString();
        return true;
    } else {
        cout << "\n❌ " << jsonResponse["message"].asString() << "\n";
        pause();
        return false;
    }
}

// ===== Product Management =====

void showAllProducts() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║          ALL PRODUCTS                  ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    string response = httpGet("/products");
    
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (!Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        cout << "Error parsing response!\n";
        pause();
        return;
    }
    
    if (!jsonResponse["success"].asBool()) {
        cout << "Error: " << jsonResponse["message"].asString() << "\n";
        pause();
        return;
    }
    
    const Json::Value products = jsonResponse["data"];
    
    if (products.empty()) {
        cout << "No products in system\n";
        pause();
        return;
    }
    
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << left << setw(8) << "ID" << setw(12) << "Code" << setw(25) << "Product Name" 
         << setw(18) << "Category" << right << setw(12) << "Price" << setw(10) << "Stock" << "\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    
    for (const auto& p : products) {
        cout << left << setw(8) << p["product_id"].asInt()
             << setw(12) << p["product_code"].asString() 
             << setw(25) << p["product_name"].asString() 
             << setw(18) << p["category_name"].asString() 
             << right << setw(12) << fixed << setprecision(2) << p["price"].asDouble() 
             << setw(10) << p["stock"].asInt();
        
        if (p["stock_status"].asString() == "Low Stock") {
            cout << " ⚠️";
        }
        cout << "\n";
    }
    
    pause();
}

void addProduct() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║            ADD NEW PRODUCT             ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    clearInputBuffer();
    
    Json::Value jsonData;
    string input;
    
    cout << "Product Code: ";
    getline(cin, input);
    jsonData["product_code"] = input;
    
    cout << "Product Name: ";
    getline(cin, input);
    jsonData["product_name"] = input;
    
    cout << "Category ID: ";
    int categoryId;
    cin >> categoryId;
    jsonData["category_id"] = categoryId;
    
    cout << "Price: ";
    double price;
    cin >> price;
    jsonData["price"] = price;
    
    cout << "Stock Quantity: ";
    int stock;
    cin >> stock;
    jsonData["stock"] = stock;
    
    cout << "Minimum Stock: ";
    int minStock;
    cin >> minStock;
    jsonData["min_stock"] = minStock;
    
    clearInputBuffer();
    cout << "Unit: ";
    getline(cin, input);
    jsonData["unit"] = input;
    
    cout << "Description: ";
    getline(cin, input);
    jsonData["description"] = input;
    
    Json::StreamWriterBuilder builder;
    string jsonString = Json::writeString(builder, jsonData);
    
    string response = httpPost("/products", jsonString);
    
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        if (jsonResponse["success"].asBool()) {
            cout << "\n✓ " << jsonResponse["message"].asString() << "\n";
        } else {
            cout << "\n❌ " << jsonResponse["message"].asString() << "\n";
        }
    }
    
    pause();
}

void updateProduct() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║           UPDATE PRODUCT               ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    // Show all products first
    string response = httpGet("/products");
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        const Json::Value products = jsonResponse["data"];
        
        cout << "All Products:\n";
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        cout << left << setw(8) << "ID" << setw(12) << "Code" << setw(25) << "Product Name" 
             << right << setw(12) << "Price" << setw(10) << "Stock" << "\n";
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        
        for (const auto& p : products) {
            cout << left << setw(8) << p["product_id"].asInt() 
                 << setw(12) << p["product_code"].asString() 
                 << setw(25) << p["product_name"].asString() 
                 << right << setw(12) << fixed << setprecision(2) << p["price"].asDouble() 
                 << setw(10) << p["stock"].asInt() << "\n";
        }
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n";
    }
    
    int productId;
    cout << "Product ID to update (0 to cancel): ";
    cin >> productId;
    
    if (productId == 0) {
        cout << "\n❌ Update cancelled\n";
        pause();
        return;
    }
    
    // Get current product data
    string prodResponse = httpGet("/products/" + to_string(productId));
    Json::Value prodJson;
    istringstream ps(prodResponse);
    
    if (!Json::parseFromStream(readerBuilder, ps, &prodJson, &errs) || !prodJson["success"].asBool()) {
        cout << "\n❌ Product not found!\n";
        pause();
        return;
    }
    
    Json::Value currentProduct = prodJson["data"];
    
    cout << "\n━━━━━━━ Current Product Data ━━━━━━━\n";
    cout << "Product Name: " << currentProduct["product_name"].asString() << "\n";
    cout << "Category ID: " << currentProduct["category_id"].asInt() << "\n";
    cout << "Price: " << currentProduct["price"].asDouble() << "\n";
    cout << "Stock: " << currentProduct["stock"].asInt() << "\n";
    cout << "Min Stock: " << currentProduct["min_stock"].asInt() << "\n";
    cout << "Unit: " << currentProduct["unit"].asString() << "\n";
    cout << "Description: " << currentProduct["description"].asString() << "\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n";
    
    clearInputBuffer();
    
    Json::Value updateData;
    string input;
    
    cout << "New Product Name (Enter to keep current): ";
    getline(cin, input);
    updateData["product_name"] = input.empty() ? currentProduct["product_name"].asString() : input;
    
    cout << "New Category ID (0 to keep current): ";
    int catId;
    cin >> catId;
    updateData["category_id"] = catId == 0 ? currentProduct["category_id"].asInt() : catId;
    
    cout << "New Price (0 to keep current): ";
    double newPrice;
    cin >> newPrice;
    updateData["price"] = newPrice == 0 ? currentProduct["price"].asDouble() : newPrice;
    
    cout << "New Stock (0 to keep current): ";
    int newStock;
    cin >> newStock;
    updateData["stock"] = newStock == 0 ? currentProduct["stock"].asInt() : newStock;
    
    cout << "New Min Stock (0 to keep current): ";
    int newMinStock;
    cin >> newMinStock;
    updateData["min_stock"] = newMinStock == 0 ? currentProduct["min_stock"].asInt() : newMinStock;
    
    clearInputBuffer();
    cout << "New Unit (Enter to keep current): ";
    getline(cin, input);
    updateData["unit"] = input.empty() ? currentProduct["unit"].asString() : input;
    
    cout << "New Description (Enter to keep current): ";
    getline(cin, input);
    updateData["description"] = input.empty() ? currentProduct["description"].asString() : input;
    
    cout << "\nConfirm update? (y/n): ";
    char confirm;
    cin >> confirm;
    
    if (confirm == 'y' || confirm == 'Y') {
        Json::StreamWriterBuilder builder;
        string jsonString = Json::writeString(builder, updateData);
        
        string updateResponse = httpPut("/products/" + to_string(productId), jsonString);
        
        Json::Value updateJson;
        istringstream us(updateResponse);
        
        if (Json::parseFromStream(readerBuilder, us, &updateJson, &errs)) {
            if (updateJson["success"].asBool()) {
                cout << "\n✓ " << updateJson["message"].asString() << "\n";
            } else {
                cout << "\n❌ " << updateJson["message"].asString() << "\n";
            }
        }
    } else {
        cout << "\n❌ Update cancelled\n";
    }
    
    pause();
}

void searchProduct() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║          SEARCH PRODUCT                ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    string keyword;
    clearInputBuffer();
    cout << "Search (Name or Code, type 0 to cancel): ";
    getline(cin, keyword);
    
    if (keyword == "0" || keyword == "cancel") {
        return;
    }
    
    string response = httpGet("/products/search/" + keyword);

    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);

    if (!Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        cout << "Error parsing response!\n";
        pause();
        return;
    }

    if (!jsonResponse["success"].asBool()) {
        cout << "Error: " << jsonResponse["message"].asString() << "\n";
        pause();
        return;
    }

    const Json::Value products = jsonResponse["data"];

    cout << "\nSearch Results:\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << left << setw(12) << "Code" << setw(25) << "Product Name" 
         << setw(18) << "Category" << right << setw(12) << "Price" << setw(10) << "Stock" << "\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";

    if (products.empty()) {
        cout << "No products found matching search\n";
    } else {
        for (const auto& p : products) {
            cout << left << setw(12) << p["product_code"].asString() 
                 << setw(25) << p["product_name"].asString() 
                 << setw(18) << p["category_name"].asString() 
                 << right << setw(12) << fixed << setprecision(2) << p["price"].asDouble() 
                 << setw(10) << p["stock"].asInt();
            if (p["stock_status"].asString() == "Low Stock") {
                cout << " ⚠️";
            }
            cout << "\n";
        }
    }

    pause();
}

void advancedSearch() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║       ADVANCED SEARCH PRODUCT          ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";

    cout << "Search Options:\n";
    cout << "1. Search by Category\n";
    cout << "2. Search by Price Range\n";
    cout << "3. Search by Category + Price Range\n";
    cout << "0. Cancel\n\n";
    cout << "Select option: ";

    int option;
    cin >> option;
    if (option == 0) return;

    Json::Value body;

    if (option == 1 || option == 3) {
        cout << "\nCategory ID: ";
        int categoryId; cin >> categoryId;
        body["category_id"] = categoryId;
    }

    if (option == 2 || option == 3) {
        cout << "\nMin Price: ";
        double minPrice; cin >> minPrice;
        cout << "Max Price: ";
        double maxPrice; cin >> maxPrice;
        body["min_price"] = minPrice;
        body["max_price"] = maxPrice;
    }

    Json::StreamWriterBuilder b;
    string response = httpPost("/products/search/advanced", Json::writeString(b, body));

    Json::Value js;
    Json::CharReaderBuilder rb;
    string errs;
    istringstream s(response);

    if (!Json::parseFromStream(rb, s, &js, &errs) || !js["success"].asBool()) {
        cout << "Error parsing/response!\n";
        cerr << "Raw: " << response << "\n";
        pause();
        return;
    }

    const Json::Value products = js["data"];
    
    cout << "\n━━━━━━━━ Search Results ━━━━━━━━\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << left << setw(12) << "Code" << setw(25) << "Product Name"
         << setw(18) << "Category" << right << setw(12) << "Price" << setw(10) << "Stock" << "\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";

    if (products.empty()) {
        cout << "No products found matching criteria\n";
    } else {
        for (const auto& p : products) {
            cout << left << setw(12) << p["product_code"].asString()
                 << setw(25) << p["product_name"].asString()
                 << setw(18) << p["category_name"].asString()
                 << right << setw(12) << fixed << setprecision(2) << p["price"].asDouble()
                 << setw(10) << p["stock"].asInt();
            if (p["stock_status"].asString() == "Low Stock") cout << " ⚠️";
            cout << "\n";
        }
    }

    pause();
}



void deleteProduct() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║           DELETE PRODUCT               ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    string response = httpGet("/products");
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        const Json::Value products = jsonResponse["data"];
        
        cout << "All Products:\n";
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        cout << left << setw(8) << "ID" << setw(12) << "Code" << setw(25) << "Product Name" 
             << right << setw(12) << "Price" << setw(10) << "Stock" << "\n";
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        
        for (const auto& p : products) {
            cout << left << setw(8) << p["product_id"].asInt() 
                 << setw(12) << p["product_code"].asString() 
                 << setw(25) << p["product_name"].asString() 
                 << right << setw(12) << fixed << setprecision(2) << p["price"].asDouble() 
                 << setw(10) << p["stock"].asInt() << "\n";
        }
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n";
    }
    
    int productId;
    cout << "Product ID to delete (0 to cancel): ";
    cin >> productId;
    
    if (productId == 0) {
        cout << "\n❌ Delete cancelled\n";
        pause();
        return;
    }
    
    cout << "\nConfirm delete? (y/n): ";
    char confirm;
    cin >> confirm;
    
    if (confirm == 'y' || confirm == 'Y') {
        string deleteResponse = httpDelete("/products/" + to_string(productId));
        
        Json::Value deleteJson;
        istringstream ds(deleteResponse);
        
        if (Json::parseFromStream(readerBuilder, ds, &deleteJson, &errs)) {
            if (deleteJson["success"].asBool()) {
                cout << "\n✓ " << deleteJson["message"].asString() << "\n";
            } else {
                cout << "\n❌ " << deleteJson["message"].asString() << "\n";
            }
        }
    } else {
        cout << "\n❌ Delete cancelled\n";
    }
    
    pause();
}

// ===== Sales System =====

void sellProduct() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║            SELL PRODUCT                ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    string response = httpGet("/products");
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (!Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        cout << "Error loading products!\n";
        pause();
        return;
    }
    
    const Json::Value products = jsonResponse["data"];
    
    cout << "Available Products:\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << left << setw(8) << "ID" << setw(12) << "Code" << setw(25) << "Product Name" 
         << right << setw(12) << "Price" << setw(10) << "Stock" << "\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    
    for (const auto& p : products) {
        if (p["stock"].asInt() > 0) {
            cout << left << setw(8) << p["product_id"].asInt() 
                 << setw(12) << p["product_code"].asString() 
                 << setw(25) << p["product_name"].asString() 
                 << right << setw(12) << fixed << setprecision(2) << p["price"].asDouble() 
                 << setw(10) << p["stock"].asInt();
            
            if (p["stock_status"].asString() == "Low Stock") {
                cout << " ⚠️";
            }
            cout << "\n";
        }
    }
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n";
    
    Json::Value saleData;
    Json::Value items(Json::arrayValue);
    
    cout << "How many different products? (0 to cancel): ";
    int numProducts;
    cin >> numProducts;
    
    if (numProducts == 0) {
        cout << "\n❌ Sale cancelled\n";
        pause();
        return;
    }
    
    double totalAmount = 0;
    
    for (int i = 0; i < numProducts; i++) {
        cout << "\nProduct #" << (i + 1) << "\n";
        
        int productId, quantity;
        double price;
        
        cout << "Product ID: ";
        cin >> productId;
        
        cout << "Quantity: ";
        cin >> quantity;
        
        string prodResponse = httpGet("/products/" + to_string(productId));
        Json::Value prodJson;
        istringstream ps(prodResponse);
        
        if (Json::parseFromStream(readerBuilder, ps, &prodJson, &errs)) {
            if (prodJson["success"].asBool()) {
                price = prodJson["data"]["price"].asDouble();
                
                Json::Value item;
                item["product_id"] = productId;
                item["quantity"] = quantity;
                item["unit_price"] = price;
                items.append(item);
                
                totalAmount += (price * quantity);
                
                cout << "Price: $" << fixed << setprecision(2) << price << "\n";
                cout << "Subtotal: $" << (price * quantity) << "\n";
            } else {
                cout << "Error: Product not found!\n";
                i--;
            }
        }
    }
    
    cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    cout << "Total Amount: $" << fixed << setprecision(2) << totalAmount << "\n";
    cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    
    cout << "\nPayment Method (Cash/Card/Transfer): ";
    string paymentMethod;
    clearInputBuffer();
    getline(cin, paymentMethod);
    
    cout << "Customer Name (optional): ";
    string customerName;
    getline(cin, customerName);
    
    cout << "\nConfirm sale? (y/n): ";
    char confirm;
    cin >> confirm;
    
    if (confirm == 'y' || confirm == 'Y') {
        saleData["user_id"] = currentUserId;
        saleData["items"] = items;
        saleData["payment_method"] = paymentMethod;
        saleData["customer_name"] = customerName;
        saleData["notes"] = "";
        
        Json::StreamWriterBuilder builder;
        string jsonString = Json::writeString(builder, saleData);
        
        string saleResponse = httpPost("/sales", jsonString);
        
        Json::Value saleJson;
        istringstream ss(saleResponse);
        
        if (Json::parseFromStream(readerBuilder, ss, &saleJson, &errs)) {
            if (saleJson["success"].asBool()) {
                cout << "\n✓ " << saleJson["message"].asString() << "\n";
                cout << "Sale ID: " << saleJson["sale_id"].asInt() << "\n";
            } else {
                cout << "\n❌ " << saleJson["message"].asString() << "\n";
            }
        }
    } else {
        cout << "\n❌ Sale cancelled\n";
    }
    
    pause();
}

// ===== Reports =====

void reportStockRemaining() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║        STOCK REMAINING REPORT          ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    string response = httpGet("/products");
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        const Json::Value products = jsonResponse["data"];
        
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        cout << left << setw(12) << "Code" << setw(25) << "Product Name" 
             << setw(18) << "Category" << right << setw(12) << "Price" << setw(10) << "Stock" << "\n";
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        
        for (const auto& p : products) {
            cout << left << setw(12) << p["product_code"].asString() 
                 << setw(25) << p["product_name"].asString() 
                 << setw(18) << p["category_name"].asString() 
                 << right << setw(12) << fixed << setprecision(2) << p["price"].asDouble() 
                 << setw(10) << p["stock"].asInt();
            
            if (p["stock_status"].asString() == "Low Stock") {
                cout << " ⚠️ ";
            }
            cout << "\n";
        }
    }
    
    pause();
}

void reportLowStock() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║          LOW STOCK REPORT              ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    string response = httpGet("/products/reports/low-stock");
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        const Json::Value products = jsonResponse["data"];
        
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        cout << left << setw(12) << "Code" << setw(25) << "Product Name" 
             << right << setw(10) << "Stock" << setw(12) << "Min Stock" << setw(12) << "Reorder" << "\n";
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        
        if (products.empty()) {
            cout << "No low stock products\n";
        } else {
            for (const auto& p : products) {
                cout << left << setw(12) << p["product_code"].asString() 
                     << setw(25) << p["product_name"].asString() 
                     << right << setw(10) << p["stock"].asInt() 
                     << setw(12) << p["min_stock"].asInt() 
                     << setw(12) << p["reorder_qty"].asInt() << " ⚠️\n";
            }
        }
    }
    
    pause();
}

void reportDailySales() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║         DAILY SALES REPORT             ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    string date;
    clearInputBuffer();
    cout << "Date (YYYY-MM-DD, 0 to cancel): ";
    getline(cin, date);
    
    if (date == "0") return;
    
    string response = httpGet("/sales/reports/daily/" + date);
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        const Json::Value sales = jsonResponse["data"]["sales"];
        const Json::Value summary = jsonResponse["data"]["summary"];
        
        cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        cout << left << setw(8) << "ID" << setw(12) << "Time" << setw(20) << "Cashier" 
             << right << setw(12) << "Amount" << setw(12) << "Payment" << "\n";
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        
        if (sales.empty()) {
            cout << "No sales for specified date\n";
        } else {
            for (const auto& s : sales) {
                cout << left << setw(8) << s["sale_id"].asInt() 
                     << setw(12) << s["sale_time"].asString() 
                     << setw(20) << s["cashier_name"].asString() 
                     << right << setw(12) << fixed << setprecision(2) << s["total_amount"].asDouble() 
                     << setw(12) << s["payment_method"].asString() << "\n";
            }
            
            cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
            cout << "Total Transactions: " << summary["total_transactions"].asInt() << "\n";
            cout << "Total Revenue: $" << fixed << setprecision(2) << summary["total_revenue"].asDouble() << "\n";
        }
    }
    
    pause();
}

void reportTotalSales() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║          TOTAL SALES REPORT            ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    string response = httpGet("/sales/reports/total");
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        const Json::Value summary = jsonResponse["data"];
        
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        cout << "Total Transactions: " << summary["total_transactions"].asInt() << " sales\n";
        cout << "Total Revenue: $" << fixed << setprecision(2) << summary["total_revenue"].asDouble() << "\n";
        cout << "Average Transaction: $" << fixed << setprecision(2) << summary["avg_transaction"].asDouble() << "\n";
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    }
    
    pause();
}

void reportMonthlySales() {
    clearScreen();
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║        MONTHLY SALES REPORT            ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    int year, month;
    cout << "Year (e.g., 2025): ";
    cin >> year;
    cout << "Month (1-12): ";
    cin >> month;
    
    string response = httpGet("/sales/reports/monthly/" + to_string(year) + "/" + to_string(month));
    Json::Value jsonResponse;
    Json::CharReaderBuilder readerBuilder;
    string errs;
    istringstream s(response);
    
    if (Json::parseFromStream(readerBuilder, s, &jsonResponse, &errs)) {
        const Json::Value sales = jsonResponse["data"]["sales"];
        const Json::Value summary = jsonResponse["data"]["summary"];
        
        cout << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        cout << left << setw(8) << "ID" << setw(12) << "Date" << setw(12) << "Time" 
             << setw(20) << "Cashier" << right << setw(12) << "Amount" << "\n";
        cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        
        if (sales.empty()) {
            cout << "No sales for specified month\n";
        } else {
            for (const auto& s : sales) {
                cout << left << setw(8) << s["sale_id"].asInt() 
                     << setw(12) << s["sale_date"].asString() 
                     << setw(12) << s["sale_time"].asString() 
                     << setw(20) << s["cashier_name"].asString() 
                     << right << setw(12) << fixed << setprecision(2) << s["total_amount"].asDouble() << "\n";
            }
            
            cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
            cout << "Total Transactions: " << summary["total_transactions"].asInt() << "\n";
            cout << "Total Revenue: $" << fixed << setprecision(2) << summary["total_revenue"].asDouble() << "\n";
        }
    }
    
    pause();
}

// ===== Menu Functions =====

void adminMenu() {
    while (true) {
        clearScreen();
        cout << "╔════════════════════════════════════════╗\n";
        cout << "║            ADMIN MENU                  ║\n";
        cout << "║  User: " << left << setw(28) << currentUsername << "║\n";
        cout << "╚════════════════════════════════════════╝\n\n";
        
        cout << "【 Product Management 】\n";
        cout << "  1. Add New Product\n";
        cout << "  2. Update Product\n";
        cout << "  3. Delete Product\n";
        cout << "  4. Show All Products\n";
        cout << "  5. Search Product\n";
        cout << "  6. Advanced Search\n\n";
        
        cout << "【 Sales 】\n";
        cout << "  7. Sell Product\n\n";
        
        cout << "【 Reports 】\n";
        cout << "  8. Stock Remaining Report\n";
        cout << "  9. Low Stock Report\n";
        cout << " 10. Daily Sales Report\n";
        cout << " 11. Monthly Sales Report\n";
        cout << " 12. Total Sales Report\n\n";
        
        cout << "  0. Logout\n\n";
        cout << "Select menu: ";
        
        int choice;
        cin >> choice;
        
        switch (choice) {
            case 1: addProduct(); break;
            case 2: updateProduct(); break;
            case 3: deleteProduct(); break;
            case 4: showAllProducts(); break;
            case 5: searchProduct(); break;
            case 6: advancedSearch(); break;
            case 7: sellProduct(); break;
            case 8: reportStockRemaining(); break;
            case 9: reportLowStock(); break;
            case 10: reportDailySales(); break;
            case 11: reportMonthlySales(); break;
            case 12: reportTotalSales(); break;
            case 0: return;
            default:
                cout << "\n❌ Invalid option!\n";
                pause();
        }
    }
}

void cashierMenu() {
    while (true) {
        clearScreen();
        cout << "╔════════════════════════════════════════╗\n";
        cout << "║           CASHIER MENU                 ║\n";
        cout << "║  User: " << left << setw(28) << currentUsername << "║\n";
        cout << "╚════════════════════════════════════════╝\n\n";
        
        cout << "【 Sales 】\n";
        cout << "  1. Sell Product\n";
        cout << "  2. Show All Products\n";
        cout << "  3. Search Product\n";
        cout << "  4. Advanced Search\n\n";
        
        cout << "【 Reports 】\n";
        cout << "  5. Stock Remaining Report\n";
        cout << "  6. Low Stock Report\n";
        cout << "  7. Daily Sales Report\n";
        cout << "  8. Monthly Sales Report\n";
        cout << "  9. Total Sales Report\n\n";
        
        cout << "  0. Logout\n\n";
        cout << "Select menu: ";
        
        int choice;
        cin >> choice;
        
        switch (choice) {
            case 1: sellProduct(); break;
            case 2: showAllProducts(); break;
            case 3: searchProduct(); break;
            case 4: advancedSearch(); break;
            case 5: reportStockRemaining(); break;
            case 6: reportLowStock(); break;
            case 7: reportDailySales(); break;
            case 8: reportMonthlySales(); break;
            case 9: reportTotalSales(); break;
            case 0: return;
            default:
                cout << "\n❌ Invalid option!\n";
                pause();
        }
    }
}

void reportDailySummary() {
    clearScreen();
    cout << "╔════════ DAILY SUMMARY ════════╗\n\n";

    string resp = httpGet("/sales/reports/summary/daily");
    Json::Value js; Json::CharReaderBuilder rb; string errs; istringstream ss(resp);
    if (!Json::parseFromStream(rb, ss, &js, &errs) || !js["success"].asBool()) {
        cout << "Error loading summary\n"; pause(); return;
    }

    auto rows = js["data"];
    cout << left << setw(12) << "Date" 
         << right << setw(10) << "Txns" 
         << setw(12) << "Qty" 
         << setw(14) << "Revenue" << "\n";
    cout << "---------------------------------------------\n";

    for (auto &r : rows) {
        cout << left  << setw(12) << r["sale_date"].asString()
             << right << setw(10) << r["total_transactions"].asInt()
             << setw(12) << r["total_qty"].asInt()
             << setw(14) << fixed << setprecision(2) << r["total_revenue"].asDouble()
             << "\n";
    }
    pause();
}

void reportDailyItems() {
    clearScreen();
    cout << "╔════════ DAILY ITEMS ═════════╗\n\n";
    string date; clearInputBuffer();
    cout << "Date (YYYY-MM-DD): "; getline(cin, date);

    string resp = httpGet("/sales/reports/summary/daily-items?date=" + date);
    Json::Value js; Json::CharReaderBuilder rb; string errs; istringstream ss(resp);
    if (!Json::parseFromStream(rb, ss, &js, &errs) || !js["success"].asBool()) {
        cout << "Error loading\n"; pause(); return;
    }

    auto rows = js["data"];
    cout << left << setw(12) << "Code" 
         << setw(25) << "Product" 
         << right << setw(10) << "Qty" 
         << setw(14) << "Revenue" << "\n";
    cout << "---------------------------------------------\n";
    for (auto &r : rows) {
        cout << left  << setw(12) << r["product_code"].asString()
             << setw(25) << r["product_name"].asString()
             << right << setw(10) << r["total_qty"].asInt()
             << setw(14) << fixed << setprecision(2) << r["total_revenue"].asDouble()
             << "\n";
    }
    pause();
}


// ===== Main Function =====

int main() {
    curl_global_init(CURL_GLOBAL_DEFAULT);
    
    cout << "╔════════════════════════════════════════╗\n";
    cout << "║     POS SYSTEM - API CLIENT            ║\n";
    cout << "║   Connecting to API Server...          ║\n";
    cout << "╚════════════════════════════════════════╝\n\n";
    
    while (true) {
        if (login()) {
            clearScreen();
            cout << "\n✓ Login successful!\n";
            cout << "Welcome " << currentUsername << " (" << currentRole << ")\n";
            pause();
            
            if (currentRole == "Admin") {
                adminMenu();
            } else if (currentRole == "Cashier") {
                cashierMenu();
            }
            
            cout << "\nLogged out successfully\n";
            pause();
        }
    }
    
    curl_global_cleanup();
    return 0;
}