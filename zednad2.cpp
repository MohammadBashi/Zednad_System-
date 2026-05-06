/**
 * Company Management System - ZEDNAD v2.0
 * A hierarchical employee management system using a tree data structure
 * Each employee can have multiple subordinates (children) and one manager (parent)
 * Implements various tree traversal algorithms for displaying and managing employees
 */

#include <iostream>
#include <string>
#include<windows.h>
#include<limits>
#include<fstream>
using namespace std;

#define MAX_STACK_SIZE 1000    // Maximum size for stack-based operations

/**
 * Employee structure representing a node in the organizational tree
 * Uses a left-child right-sibling representation for the tree structure
 */
struct employee {
    int id, salary;            // Employee identification and compensation
    string name, position;      // Employee personal and professional information
    employee* firstChild;       // Pointer to the first subordinate (leftmost child)
    employee* nextSibling;      // Pointer to the next employee at the same level
    employee* manager;          // Pointer to the direct supervisor (parent node)
    int managerId;              // ID of the manager (used for file operations)

    /**
     * Constructor to initialize a new employee
     * @param i - Employee ID
     * @param n - Employee name
     * @param posi - Job position/title
     * @param sal - Salary
     */
    employee(int i, string n, string posi, int sal) {
        id = i;
        name = n;
        salary = sal;
        position = posi;
        firstChild = nullptr;   // No subordinates initially
        nextSibling = nullptr;  // No siblings initially
        manager = nullptr;      // No manager assigned yet
        managerId = -1;         // -1 indicates no manager (or CEO)
    }
};

/**
 * Company class - Manages the entire organizational structure
 * Implements tree operations for employee management
 */
class Company {
private:
    employee* boss;             // Root node of the tree (CEO)
    int emp_count;              // Total number of employees in the company

    /**
     * Recursive search for an employee by ID
     * Traverses the tree using depth-first search
     * @param root - Starting node for search
     * @param id - Employee ID to find
     * @return Pointer to employee if found, nullptr otherwise
     */
    employee* searchRecursive(employee* root, int id) {
        if (!root) return nullptr;                // Base case: empty node
        if (root->id == id) return root;          // Found the employee

        // First, search through all children (subordinates)
        employee* found = searchRecursive(root->firstChild, id);
        if (found) return found;

        // Then, search through all siblings (same-level employees)
        return searchRecursive(root->nextSibling, id);
    }

    /**
     * Stack-based search for an employee by ID
     * More efficient than recursive for deep trees, avoids stack overflow
     * @param id - Employee ID to find
     * @return Pointer to employee if found, nullptr otherwise
     */
    employee* searchStack(int id) {
        if (!boss) return nullptr;                 // Empty company

        employee* stack[MAX_STACK_SIZE];           // Manual stack implementation
        int top = -1;
        stack[++top] = boss;                        // Start with CEO

        while (top >= 0) {
            employee* current = stack[top--];       // Pop from stack

            if (current->id == id) return current;  // Found the employee

            // Push siblings first (they will be processed after children)
            if (current->nextSibling) {
                stack[++top] = current->nextSibling;
            }

            // Push children (they will be processed before siblings due to LIFO)
            if (current->firstChild) {
                stack[++top] = current->firstChild;
            }
        }
        return nullptr;                             // Employee not found
    }

    /**
     * Recursively prints the organizational structure in a tree format
     * Uses ASCII characters to create visual hierarchy
     * @param node - Current employee to display
     * @param prefix - String prefix for indentation and tree lines
     * @param isLast - Indicates if this node is the last child of its parent
     */
    void printTreeStructure(employee* node, string prefix, bool isLast) {
        if (!node) return;

        // Display the current node with appropriate tree symbols
        cout << prefix;
        cout << (isLast ? "|__ " : "|-- ");
        cout << node->name << " (ID: " << node->id
            << ", " << node->position
            << ", $" << node->salary << ")\n";

        // Update prefix for children
        prefix += isLast ? "    " : "|   ";

        // Recursively display all children
        employee* child = node->firstChild;
        while (child) {
            bool last = (child->nextSibling == nullptr);
            printTreeStructure(child, prefix, last);
            child = child->nextSibling;
        }
    }

    /**
     * Deletes an entire subtree starting from the given node
     * Handles memory deallocation and updates parent's child pointers
     * @param node - Root of the subtree to delete
     */
    void deleteSubtree(employee* node) {
        if (!node) return;

        // Remove node from its parent's children list
        if (node->manager) {
            employee* manager = node->manager;

            // If this node is the first child, update firstChild pointer
            if (manager->firstChild == node) {
                manager->firstChild = node->nextSibling;
            }
            else {
                // Otherwise, find the previous sibling and update its nextSibling
                employee* prev = manager->firstChild;
                while (prev && prev->nextSibling != node) {
                    prev = prev->nextSibling;
                }
                if (prev) {
                    prev->nextSibling = node->nextSibling;
                }
            }
        }
        else if (node == boss) {
            // If deleting CEO, clear boss pointer
            boss = nullptr;
        }

        // Recursively delete all children first
        employee* child = node->firstChild;
        while (child) {
            employee* nextChild = child->nextSibling;
            deleteSubtree(child);
            child = nextChild;
        }

        delete node;            // Free memory for current node
        emp_count--;            // Decrement employee count
    }

    /**
     * Calculates the height/depth of the tree from given node
     * Height is the number of levels in the longest path to a leaf
     * @param node - Starting node
     * @return Maximum depth from this node
     */
    int calculateHeight(employee* node) {
        if (!node) return 0;

        int maxHeight = 0;
        employee* child = node->firstChild;

        // Find the deepest child's height
        while (child) {
            int childHeight = calculateHeight(child);
            if (childHeight > maxHeight) {
                maxHeight = childHeight;
            }
            child = child->nextSibling;
        }

        return maxHeight + 1;   // Add current node
    }

    /**
     * Counts total number of employees in a subtree
     * Includes the current node and all its descendants
     * @param node - Root of the subtree
     * @return Number of employees in the subtree
     */
    int countSubtreeEmployees(employee* node) {
        if (!node) return 0;

        int count = 1;          // Count current node

        // Recursively count all children
        employee* child = node->firstChild;
        while (child) {
            count += countSubtreeEmployees(child);
            child = child->nextSibling;
        }

        return count;
    }

    /**
     * Recursively saves employee data to file (pre-order traversal)
     * Format: ID,Name,Position,Salary,ManagerID
     * @param node - Current employee to save
     * @param file - Output file stream
     */
    void saveToFileRecursive(employee* node, ofstream& file) {
        if (!node) return;

        // Write employee data in CSV format
        file << node->id << ","
            << node->name << ","
            << node->position << ","
            << node->salary << ",";

        if (node->manager) {
            file << node->manager->id;      // Store manager's ID
        }
        else {
            file << "-1";                    // -1 indicates CEO (no manager)
        }

        file << endl;

        // Recursively save all children
        employee* child = node->firstChild;
        while (child) {
            saveToFileRecursive(child, file);
            child = child->nextSibling;
        }
    }

    /**
     * Recursively loads employee data from file
     * Creates employee objects and stores them temporarily in array
     * @param file - Input file stream
     * @param employees - Array to store created employee objects
     * @param index - Current index in employees array (passed by reference)
     * @return Created employee node
     */
    employee* loadFromFileRecursive(ifstream& file, employee** employees, int& index) {
        if (file.eof()) return nullptr;

        string line;
        getline(file, line);

        if (line.empty()) return nullptr;

        // Parse CSV line
        int id, salary, managerId;
        string name, position;

        size_t pos1 = line.find(',');
        size_t pos2 = line.find(',', pos1 + 1);
        size_t pos3 = line.find(',', pos2 + 1);
        size_t pos4 = line.find(',', pos3 + 1);

        id = stoi(line.substr(0, pos1));
        name = line.substr(pos1 + 1, pos2 - pos1 - 1);
        position = line.substr(pos2 + 1, pos3 - pos2 - 1);
        salary = stoi(line.substr(pos3 + 1, pos4 - pos3 - 1));
        managerId = stoi(line.substr(pos4 + 1));

        // Create new employee
        employee* newEmp = new employee(id, name, position, salary);
        employees[index++] = newEmp;

        // Store manager ID for later linking
        newEmp->id = id;
        newEmp->managerId = managerId;

        return newEmp;
    }

public:
    /**
     * Constructor - Initializes empty company
     */
    Company() {
        boss = nullptr;
        emp_count = 0;
    }

    /**
     * Destructor - Ensures all memory is freed
     */
    ~Company() {
        clearAll();
    }

    /**
     * Removes all employees from the company
     * Deallocates all memory and resets counters
     */
    void clearAll() {
        if (boss) {
            deleteSubtree(boss);    // Delete entire tree starting from CEO
        }
        boss = nullptr;
        emp_count = 0;
    }

    /**
     * Checks if company has any employees
     * @return true if no employees (including CEO), false otherwise
     */
    bool isEmpty() {
        return boss == nullptr;
    }

    /**
     * Adds the first employee (CEO) to the company
     * @param id - CEO's ID
     * @param name - CEO's name
     * @param position - CEO's job title
     * @param salary - CEO's salary
     * @return true if successful, false if CEO already exists or invalid input
     */
    bool addCEO(int id, string name, string position, int salary) {
        if (boss) {
            cout << "Error: CEO already exists!\n";
            return false;
        }
        // Validate input
        if (id <= 0) {
            cout << "Error: Invalid ID!\n";
            return false;
        }

        if (salary < 0) {
            cout << "Error: Salary cannot be negative!\n";
            return false;
        }

        boss = new employee(id, name, position, salary);
        emp_count = 1;

        cout << "\n✅ CEO added successfully!\n";
        cout << "  Name: " << name << "\n";
        cout << "  ID: " << id << "\n";
        cout << "  Position: " << position << "\n";
        cout << "  Salary: $" << salary << "\n\n";

        return true;
    }

    /**
     * Hires a new employee under a specified manager
     * @param managerID - ID of the hiring manager
     * @param newID - New employee's ID
     * @param name - New employee's name
     * @param position - New employee's job title
     * @param salary - New employee's salary
     * @return true if successful, false if validation fails
     */
    bool hireEmployee(int managerID, int newID, string name, string position, int salary) {
        if (isEmpty()) {
            cout << "Error: Company is empty. Add CEO first.\n";
            return false;
        }

        // Validate input
        if (newID <= 0) {
            cout << "Error: Invalid employee ID!\n";
            return false;
        }

        if (salary < 0) {
            cout << "Error: Salary cannot be negative!\n";
            return false;
        }

        // Find the manager
        employee* manager = searchStack(managerID);
        if (!manager) {
            cout << "Error: Manager with ID " << managerID << " not found!\n";
            return false;
        }

        // Check for duplicate ID
        if (searchStack(newID)) {
            cout << "Error: Employee ID " << newID << " already exists!\n";
            return false;
        }

        // Create new employee
        employee* newEmp = new employee(newID, name, position, salary);
        newEmp->manager = manager;

        // Add as first child if manager has no subordinates
        if (!manager->firstChild) {
            manager->firstChild = newEmp;
        }
        else {
            // Otherwise, add as last sibling
            employee* lastChild = manager->firstChild;
            while (lastChild->nextSibling) {
                lastChild = lastChild->nextSibling;
            }
            lastChild->nextSibling = newEmp;
        }

        emp_count++;

        cout << "\n✅ Employee hired successfully!\n";
        cout << "  Name: " << name << "\n";
        cout << "  ID: " << newID << "\n";
        cout << "  Position: " << position << "\n";
        cout << "  Salary: $" << salary << "\n";
        cout << "  Manager: " << manager->name << " (ID: " << manager->id << ")\n\n";

        return true;
    }

    /**
     * Fires an employee and all their subordinates
     * @param id - ID of employee to fire
     * @return true if successful, false if employee not found or is CEO
     */
    bool fireEmployee(int id) {
        if (isEmpty()) {
            cout << "Error: Company is empty!\n";
            return false;
        }

        // Prevent firing CEO through this method
        if (boss->id == id) {
            cout << "Error: Cannot fire CEO using this method!\n";
            cout << "Use 'Replace CEO' option instead.\n";
            return false;
        }

        // Find the employee
        employee* emp = searchStack(id);
        if (!emp) {
            cout << "Error: Employee with ID " << id << " not found!\n";
            return false;
        }

        // Count subordinates for warning message
        int subordinatesCount = countSubtreeEmployees(emp) - 1;

        // Show warning and ask for confirmation
        cout << "\n⚠️  Warning: This action will fire:\n";
        cout << "   - " << emp->name << " (ID: " << emp->id << ")\n";
        if (subordinatesCount > 0) {
            cout << "   - " << subordinatesCount << " subordinate(s)\n";
        }
        cout << "\nAre you sure? (1=Yes, 0=No): ";

        int confirm;
        cin >> confirm;

        if (confirm != 1) {
            cout << "Operation cancelled.\n";
            return false;
        }

        // Perform the firing
        deleteSubtree(emp);

        cout << "\n✅ Employee and all subordinates fired successfully!\n";
        cout << "  Total employees removed: " << subordinatesCount + 1 << "\n\n";

        return true;
    }

    /**
     * Replaces the CEO with new information while preserving subordinates
     * @param newID - New CEO's ID
     * @param newName - New CEO's name
     * @param newPosition - New CEO's position
     * @param newSalary - New CEO's salary
     * @return true if successful, false if validation fails
     */
    bool replaceCEO(int newID, string newName, string newPosition, int newSalary) {
        if (!boss) {
            cout << "Error: No CEO to replace!\n";
            return false;
        }

        // Validate input
        if (newID <= 0) {
            cout << "Error: Invalid ID!\n";
            return false;
        }

        // Check if new ID is already taken
        if (searchStack(newID)) {
            cout << "Error: Employee ID " << newID << " already exists!\n";
            return false;
        }

        // Update CEO information (preserves children)
        boss->id = newID;
        boss->name = newName;
        boss->position = newPosition;
        boss->salary = newSalary;

        cout << "\n✅ CEO replaced successfully!\n";
        cout << "  New CEO: " << newName << " (ID: " << newID << ")\n\n";

        return true;
    }

    /**
     * Displays the complete organizational structure as a tree
     * Shows hierarchy and relationships between employees
     */
    void displayStructure() {
        if (isEmpty()) {
            cout << "\nCompany structure is empty.\n";
            return;
        }

        cout << "\n";
        cout << "==============================================================\n";
        cout << "||                 ORGANIZATIONAL STRUCTURE                 ||\n";
        cout << "==============================================================\n\n";

        cout << "CEO: " << boss->name
            << " (ID: " << boss->id
            << ", " << boss->position
            << ", Salary: $" << boss->salary << ")\n\n";

        cout << "Subordinates:\n";
        cout << "------------------\n";

        printTreeStructure(boss, "", true);

        cout << "\n============================================================\n";
        cout << "||      Total Employees: " << emp_count;
        for (int i = to_string(emp_count).length(); i < 6; i++) cout << " ";
        cout << "Levels: " << getLevels() << "        ||\n";
        cout << "===============================================================\n\n";
    }

    /**
     * Displays all employees using pre-order traversal
     * Shows parent before children, left to right
     */
    void displayAllPreOrder() {
        if (isEmpty()) {
            cout << "\nNo employees to display.\n";
            return;
        }

        cout << "\n";
        cout << "=============================================================\n";
        cout << "||                  ALL EMPLOYEES (PRE-ORDER)              ||\n";
        cout << "=============================================================\n\n";

        // Stack for iterative pre-order traversal
        employee* stack[MAX_STACK_SIZE];
        int top = -1;
        stack[++top] = boss;
        int counter = 1;

        while (top >= 0) {
            employee* current = stack[top--];

            // Display current employee
            cout << counter++ << ". ";
            cout << "ID: " << current->id;
            cout << " | Name: " << current->name;
            cout << " | Position: " << current->position;
            cout << " | Salary: $" << current->salary;

            if (current->manager) {
                cout << " | Manager: " << current->manager->name;
            }
            else {
                cout << " | Manager: CEO";
            }
            cout << endl;

            // Push siblings first (right to left for correct order)
            if (current->nextSibling) {
                stack[++top] = current->nextSibling;
            }

            // Push children (will be processed after siblings due to stack LIFO)
            if (current->firstChild) {
                stack[++top] = current->firstChild;
            }
        }

        cout << "\nTotal: " << emp_count << " employees\n\n";
    }

    /**
     * Displays all employees using post-order traversal
     * Shows children before parent
     */
    void displayAllPostOrder() {
        if (isEmpty()) {
            cout << "\nNo employees to display.\n";
            return;
        }

        cout << "\n";
        cout << "=============================================================\n";
        cout << "||                 ALL EMPLOYEES (POST-ORDER)              ||\n";
        cout << "=============================================================\n\n";

        // Two-stack method for post-order traversal
        employee* stack1[MAX_STACK_SIZE];
        employee* stack2[MAX_STACK_SIZE];
        int top1 = -1, top2 = -1;
        int counter = 1;

        stack1[++top1] = boss;

        // First stack: process in root-right-left order
        while (top1 >= 0) {
            employee* current = stack1[top1--];
            stack2[++top2] = current;  // Push to second stack

            // Push children (left to right)
            employee* child = current->firstChild;
            while (child) {
                stack1[++top1] = child;
                child = child->nextSibling;
            }
        }

        // Second stack gives post-order (left-right-root)
        while (top2 >= 0) {
            employee* current = stack2[top2--];

            cout << counter++ << ". ";
            cout << "ID: " << current->id;
            cout << " | Name: " << current->name;
            cout << " | Position: " << current->position;
            cout << " | Salary: $" << current->salary;

            if (current->manager) {
                cout << " | Manager: " << current->manager->name;
            }
            else {
                cout << " | Manager: CEO";
            }
            cout << endl;
        }

        cout << "\nTotal: " << emp_count << " employees\n\n";
    }

    /**
     * Searches and displays detailed information about an employee
     * @param id - Employee ID to search for
     */
    void searchEmployee(int id) {
        if (isEmpty()) {
            cout << "\nCompany is empty. No employees to search.\n";
            return;
        }

        employee* emp = searchStack(id);

        if (!emp) {
            cout << "\nEmployee with ID " << id << " not found.\n";
            return;
        }

        // Display employee details
        cout << "\n";
        cout << "════════════════════════════════════════════════════════════\n";
        cout << "                     EMPLOYEE DETAILS                      \n";
        cout << "════════════════════════════════════════════════════════════\n\n";

        cout << "ID:           " << emp->id << "\n";
        cout << "Name:         " << emp->name << "\n";
        cout << "Position:     " << emp->position << "\n";
        cout << "Salary:       $" << emp->salary << "\n";

        if (emp->manager) {
            cout << "Manager:      " << emp->manager->name
                << " (ID: " << emp->manager->id << ")\n";
        }
        else {
            cout << "Manager:      CEO (No Manager)\n";
        }

        // Count direct subordinates
        int directSubordinates = 0;
        employee* child = emp->firstChild;
        while (child) {
            directSubordinates++;
            child = child->nextSibling;
        }

        cout << "Subordinates: " << directSubordinates << " direct\n";

        // Count total subordinates (including indirect)
        int totalSubordinates = countSubtreeEmployees(emp) - 1;
        cout << "              " << totalSubordinates << " total (including indirect)\n\n";
    }

    /**
     * Updates an employee's salary
     * @param id - Employee ID
     * @param newSalary - New salary value
     * @return true if successful, false if employee not found or invalid salary
     */
    bool updateSalary(int id, int newSalary) {
        if (isEmpty()) {
            cout << "Error: Company is empty!\n";
            return false;
        }

        if (newSalary < 0) {
            cout << "Error: Salary cannot be negative!\n";
            return false;
        }

        employee* emp = searchStack(id);
        if (!emp) {
            cout << "Error: Employee with ID " << id << " not found!\n";
            return false;
        }

        int oldSalary = emp->salary;
        emp->salary = newSalary;

        cout << "\n✅ Salary updated successfully!\n";
        cout << "  Employee: " << emp->name << " (ID: " << id << ")\n";
        cout << "  Old Salary: $" << oldSalary << "\n";
        cout << "  New Salary: $" << newSalary << "\n";
        cout << "  Difference: $" << (newSalary - oldSalary) << "\n\n";

        return true;
    }

    /**
     * Displays the chain of supervisors from an employee up to CEO
     * @param id - Employee ID
     */
    void displaySupervisorChain(int id) {
        if (isEmpty()) {
            cout << "\nCompany is empty.\n";
            return;
        }

        employee* emp = searchStack(id);
        if (!emp) {
            cout << "\nEmployee with ID " << id << " not found.\n";
            return;
        }

        cout << "\n";
        cout << "════════════════════════════════════════════════════════════\n";
        cout << "                 SUPERVISOR CHAIN FOR: " << emp->name;
        for (int i = emp->name.length(); i < 20; i++) cout << " ";
        cout << "\n";
        cout << "════════════════════════════════════════════════════════════\n\n";

        employee* current = emp;
        int level = 0;

        cout << "Employee: " << current->name
            << " (ID: " << current->id
            << ", " << current->position << ")\n\n";

        cout << "Supervisors (from direct manager to CEO):\n";
        cout << "------------------------------------------\n";

        current = current->manager;

        if (!current) {
            cout << "No supervisors (This employee is the CEO)\n";
        }
        else {
            while (current) {
                level++;
                cout << level << ". " << current->name
                    << " (ID: " << current->id
                    << ", " << current->position
                    << ", Salary: $" << current->salary << ")\n";

                current = current->manager;
            }
            cout << "\nTotal supervisors: " << level << "\n";
        }
        cout << endl;
    }

    /**
     * Returns the number of administrative levels in the company
     * @return Height of the tree (number of levels)
     */
    int getLevels() {
        return calculateHeight(boss);
    }

    /**
     * Returns the total number of employees
     * @return Employee count
     */
    int getEmployeeCount() {
        return emp_count;
    }

    /**
     * Saves all employee data to a file
     * @param filename - Name of the file to save to
     * @return true if successful, false if error
     */
    bool saveToFile(string filename) {
        if (isEmpty()) {
            cout << "No data to save. Company is empty.\n";
            return false;
        }

        ofstream file(filename);
        if (!file.is_open()) {
            cout << "Error: Cannot open file " << filename << " for writing.\n";
            return false;
        }

        saveToFileRecursive(boss, file);
        file.close();

        cout << "\n✅ Data saved successfully to " << filename << "\n";
        cout << "  Total employees saved: " << emp_count << "\n\n";

        return true;
    }

    /**
     * Loads employee data from a file
     * @param filename - Name of the file to load from
     * @return true if successful, false if error
     */
    bool loadFromFile(string filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            cout << "Error: Cannot open file " << filename << " for reading.\n";
            return false;
        }

        // Clear existing data
        clearAll();

        // Temporary storage for employees
        employee* employees[MAX_STACK_SIZE];
        int employeeCount = 0;

        string line;
        while (getline(file, line) && !line.empty()) {
            // Parse CSV line
            size_t pos1 = line.find(',');
            size_t pos2 = line.find(',', pos1 + 1);
            size_t pos3 = line.find(',', pos2 + 1);
            size_t pos4 = line.find(',', pos3 + 1);

            if (pos1 == string::npos || pos2 == string::npos ||
                pos3 == string::npos || pos4 == string::npos) {
                continue; // Skip invalid lines
            }

            int id = stoi(line.substr(0, pos1));
            string name = line.substr(pos1 + 1, pos2 - pos1 - 1);
            string position = line.substr(pos2 + 1, pos3 - pos2 - 1);
            int salary = stoi(line.substr(pos3 + 1, pos4 - pos3 - 1));
            int managerId = stoi(line.substr(pos4 + 1));

            // Create employee
            employee* newEmp = new employee(id, name, position, salary);
            employees[employeeCount++] = newEmp;

            // Set as CEO if no manager
            if (managerId == -1) {
                boss = newEmp;
            }
            else {
                newEmp->managerId = managerId;
            }
        }

        file.close();

        // Link employees with their managers
        for (int i = 0; i < employeeCount; i++) {
            employee* emp = employees[i];

            if (emp != boss && emp->managerId != -1) {
                // Find manager
                for (int j = 0; j < employeeCount; j++) {
                    if (employees[j]->id == emp->managerId) {
                        emp->manager = employees[j];

                        // Add as child to manager
                        if (!employees[j]->firstChild) {
                            employees[j]->firstChild = emp;
                        }
                        else {
                            employee* lastChild = employees[j]->firstChild;
                            while (lastChild->nextSibling) {
                                lastChild = lastChild->nextSibling;
                            }
                            lastChild->nextSibling = emp;
                        }
                        break;
                    }
                }
            }
        }

        emp_count = employeeCount;

        cout << "\n✅ Data loaded successfully from " << filename << "\n";
        cout << "  Total employees loaded: " << emp_count << "\n\n";

        return true;
    }

    /**
     * Displays the main menu with company status
     */
    void displayMainMenu() {
        system("cls");

        // Display header with company info
        cout << "\n";
        cout << "==============================================================\n";
        cout << "||         COMPANY MANAGEMENT SYSTEM - ZEDNAD v2.0          ||\n";
        cout << "==============================================================\n";

        if (boss) {
            cout << "📊  CEO: " << boss->name;
            for (int i = boss->name.length(); i < 45; i++) cout << " ";
            cout << "📊\n";
            cout << "📊  Employees: " << emp_count;
            for (int i = to_string(emp_count).length(); i < 40; i++) cout << " ";
            cout << "📊\n";
        }
        else {
            cout << "📊  Status: No CEO assigned";
            for (int i = 24; i < 48; i++) cout << " ";
            cout << "📊\n";
        }

        cout << "=============================================================\n";
        cout << "||                                                          ||\n";
        cout << "||  1.  Add CEO                                             ||\n";
        cout << "||  2.  Display Organizational Structure                    ||\n";
        cout << "||  3.  Display All Employees (Pre-order)                   ||\n";
        cout << "||  4.  Display All Employees (Post-order)                  ||\n";
        cout << "||  5.  Hire New Employee                                   ||\n";
        cout << "||  6.  Fire Employee (and Subordinates)                    ||\n";
        cout << "||  7.  Search for Employee                                 ||\n";
        cout << "||  8.  Update Employee Salary                              ||\n";
        cout << "||  9.  Show Supervisor Chain                               ||\n";
        cout << "||  10. Replace CEO                                         ||\n";
        cout << "||  11. Show Administrative Levels                          ||\n";
        cout << "||  12. Show Employee Count                                 ||\n";
        cout << "||  13. Save Data to File                                   ||\n";
        cout << "||  14. Load Data from File                                 ||\n";
        cout << "||  15. Clear All Data                                      ||\n";
        cout << "||  0.  Exit                                                ||\n";
        cout << "||                                                          ||\n";
        cout << "=============================================================\n\n";

        cout << "Enter your choice (0-15): ";
    }

    /**
     * Asks user for confirmation before performing an action
     * @param message - Confirmation message to display
     * @return true if user confirms (enters 1), false otherwise
     */
    bool confirmAction(string message) {
        cout << "\n" << message << " (1=Yes, 0=No): ";
        int choice;
        cin >> choice;
        return choice == 1;
    }
};

/**
 * Main function - Program entry point
 * Displays menu and handles user interaction
 */
int main() {
    Company company;            // Create company instance
    int choice;                 // User's menu choice

    do {
        company.displayMainMenu();
        cin >> choice;

        // Handle user's menu selection
        switch (choice) {
        case 1: { // Add CEO
            int id, salary;
            string name, position;

            cout << "=============================================================\n";
            cout << "||                       ADD NEW CEO                       ||\n";
            cout << "=============================================================\n\n";

            cout << "Enter CEO ID: ";
            cin >> id;
            cin.ignore();

            cout << "Enter CEO Name: ";
            getline(cin, name);

            cout << "Enter CEO Position: ";
            getline(cin, position);

            cout << "Enter CEO Salary: $";
            cin >> salary;

            company.addCEO(id, name, position, salary);
            break;
        }

        case 2: // Display organizational structure
            company.displayStructure();
            break;

        case 3: // Display all employees (Pre-order)
            company.displayAllPreOrder();
            break;

        case 4: // Display all employees (Post-order)
            company.displayAllPostOrder();
            break;

        case 5: { // Hire new employee
            int managerID, newID, salary;
            string name, position;

            cout << "===========================================================\n";
            cout << "||                    HIRE NEW EMPLOYEE                   ||\n";
            cout << "===========================================================\n\n";

            cout << "Enter Manager ID: ";
            cin >> managerID;

            cout << "Enter New Employee ID: ";
            cin >> newID;
            cin.ignore();

            cout << "Enter New Employee Name: ";
            getline(cin, name);

            cout << "Enter New Employee Position: ";
            getline(cin, position);

            cout << "Enter New Employee Salary: $";
            cin >> salary;

            company.hireEmployee(managerID, newID, name, position, salary);
            break;
        }

        case 6: { // Fire employee
            int id;

            cout << "===========================================================\n";
            cout << "||                      FIRE EMPLOYEE                     ||\n";
            cout << "===========================================================\n\n";

            cout << "Enter Employee ID to fire: ";
            cin >> id;

            company.fireEmployee(id);
            break;
        }

        case 7: { // Search employee
            int id;

            cout << "============================================================\n";
            cout << "||                     SEARCH EMPLOYEE                    || \n";
            cout << "============================================================\n\n";

            cout << "Enter Employee ID to search: ";
            cin >> id;

            company.searchEmployee(id);
            break;
        }

        case 8: { // Update salary
            int id, newSalary;

            cout << "============================================================\n";
            cout << "||                    UPDATE EMPLOYEE SALARY               ||\n";
            cout << "============================================================\n\n";

            cout << "Enter Employee ID: ";
            cin >> id;

            cout << "Enter New Salary: $";
            cin >> newSalary;

            company.updateSalary(id, newSalary);
            break;
        }

        case 9: { // Show supervisor chain
            int id;

            cout << "============================================================\n";
            cout << "||                 SHOW SUPERVISOR CHAIN                   ||\n";
            cout << "============================================================\n\n";

            cout << "Enter Employee ID: ";
            cin >> id;

            company.displaySupervisorChain(id);
            break;
        }

        case 10: { // Replace CEO
            int newID, newSalary;
            string newName, newPosition;

            cout << "============================================================\n";
            cout << "||                       REPLACE CEO                       ||\n";
            cout << "============================================================\n\n";

            cout << "Enter New CEO ID: ";
            cin >> newID;
            cin.ignore();

            cout << "Enter New CEO Name: ";
            getline(cin, newName);

            cout << "Enter New CEO Position: ";
            getline(cin, newPosition);

            cout << "Enter New CEO Salary: $";
            cin >> newSalary;

            company.replaceCEO(newID, newName, newPosition, newSalary);
            break;
        }

        case 11: // Show administrative levels
            cout << "============================================================\n";
            cout << "||              ADMINISTRATIVE LEVELS                      ||\n";
            cout << "============================================================\n\n";

            cout << "Number of administrative levels: " << company.getLevels() << "\n\n";
            break;

        case 12: // Show employee count
            cout << "============================================================\n";
            cout << "||                 EMPLOYEE COUNT                          ||\n";
            cout << "============================================================\n\n";

            cout << "Total number of employees: " << company.getEmployeeCount() << "\n\n";
            break;

        case 13: { // Save data to file
            string filename;

            cout << "============================================================\n";
            cout << "||                    SAVE DATA TO FILE                    ||\n";
            cout << "============================================================\n\n";

            cout << "Enter filename (e.g., company_data.txt): ";
            getline(cin, filename);

            company.saveToFile(filename);
            break;
        }

        case 14: { // Load data from file
            string filename;

            cout << "============================================================\n";
            cout << "||                   LOAD DATA FROM FILE                   ||\n";
            cout << "============================================================\n\n";

            cout << "Enter filename to load: ";
            getline(cin, filename);

            company.loadFromFile(filename);
            break;
        }

        case 15: { // Clear all data
            cout << "=============================================================\n";
            cout << "||                     CLEAR ALL DATA                      ||\n";
            cout << "=============================================================\n\n";

            if (company.confirmAction("Are you sure you want to clear all data? This cannot be undone.")) {
                company.clearAll();
                cout << "\n✅ All data cleared successfully!\n\n";
            }
            else {
                cout << "\nOperation cancelled.\n\n";
            }
            break;
        }

        case 0: // Exit
            cout << "============================================================\n";
            cout << "||               THANK YOU FOR USING ZEDNAD                ||\n";
            cout << "||               Company Management System                 ||\n";
            cout << "============================================================\n\n";
            break;

        default:
            cout << "Invalid choice! Please enter a number between 0 and 15.\n\n";
            break;
        }

        // Wait for user to press Enter before continuing (except when exiting)
        if (choice != 0) {
            cout << "Press Enter to continue...";
            cin.ignore();
            cin.get();
        }

    } while (choice != 0);

    return 0;
}