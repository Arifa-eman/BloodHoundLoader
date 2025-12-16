// BloodHoundLoader_Complete.cpp - Shows ALL data properly
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include "json.hpp"

using namespace std;
using json = nlohmann::json;

class BloodHoundLoader {
private:
    // Track counts and data
    map<string, int> objectCounts;
    map<string, vector<string>> usersInOUs;
    map<string, vector<string>> groupMembers;
    map<string, vector<pair<string, string>>> relationships; // from -> (to, type)

public:
    void run() {
        cout << "==================================================\n";
        cout << "       BLOODHOUND DATA LOADER \n";
        cout << "==================================================\n\n";

        // Load and display each file
        loadAndShowOUs();
        loadAndShowUsers();
        loadAndShowGroups();
        loadAndShowComputers();
        loadAndShowContainers();
        loadAndShowDomains();
        loadAndShowGPOs();

        // Show summary
        showCompleteSummary();
    }

    // ==================== OU FILE ====================
    void loadAndShowOUs() {
        cout << "\n1️)- ORGANIZATIONAL UNITS (OUs)\n";
        cout << "================================\n";

        string filename = "data/20250729161807_ous.json";
        ifstream file(filename.c_str());

        if (!file) {
            cout << "File not found: " << filename << endl;
            return;
        }

        try {
            json data;
            file >> data;

            if (!data.contains("data")) {
                cout << "No data field in JSON" << endl;
                return;
            }

            int count = data["data"].size();
            objectCounts["OUs"] = count;
            cout << "Found " << count << " Organizational Units:\n\n";

            for (size_t i = 0; i < data["data"].size(); i++) {
                json ou = data["data"][i];

                // Get OU info
                string ouId = ou["ObjectIdentifier"];
                string ouName = ou["Properties"]["name"];
                string domain = ou["Properties"]["domain"];

                cout << "   OU: " << ouName << endl;
                cout << "   ID: " << ouId << endl;
                cout << "   Domain: " << domain << endl;

                // Show ACEs (relationships)
                if (ou.contains("Aces")) {
                    int aceCount = ou["Aces"].size();
                    cout << "   Relationships: " << aceCount << " ACEs" << endl;

                    // Store relationships
                    for (size_t j = 0; j < ou["Aces"].size(); j++) {
                        json ace = ou["Aces"][j];
                        string targetId = ace["PrincipalSID"];
                        string relation = ace["RightName"];
                        relationships[ouId].push_back(make_pair(targetId, relation));
                    }
                }

                // Show Child Objects
                if (ou.contains("ChildObjects")) {
                    int childCount = ou["ChildObjects"].size();
                    cout << "   Contains: " << childCount << " child objects" << endl;

                    for (size_t j = 0; j < ou["ChildObjects"].size(); j++) {
                        json child = ou["ChildObjects"][j];
                        string childId = child["ObjectIdentifier"];
                        string childType = child["ObjectType"];

                        cout << "     • " << childId << " (" << childType << ")" << endl;

                        // Store users in OUs
                        if (childType == "User") {
                            usersInOUs[ouName].push_back(childId);
                        }
                    }
                }

                cout << endl;
            }

        }
        catch (exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }

    // ==================== USERS FILE ====================
    void loadAndShowUsers() {
        cout << "\n2️)- USER ACCOUNTS\n";
        cout << "=================\n";

        string filename = "data/20250729161807_users.json";
        ifstream file(filename.c_str());

        if (!file) {
            cout << "File not found: " << filename << endl;
            return;
        }

        try {
            json data;
            file >> data;

            if (!data.contains("data")) return;

            int count = data["data"].size();
            objectCounts["Users"] = count;
            cout << "Found " << count << " User Accounts:\n\n";

            int enabledCount = 0;
            int adminCount = 0;
            int disabledCount = 0;

            for (size_t i = 0; i < data["data"].size(); i++) {
                json user = data["data"][i];

                // Get user info with safe access
                string userId = user["ObjectIdentifier"];
                string userName = "Unknown";
                bool enabled = true;
                bool isAdmin = false;

                if (user.contains("Properties")) {
                    json props = user["Properties"];

                    if (props.contains("name") && props["name"].is_string()) {
                        userName = props["name"];
                    }

                    if (props.contains("enabled") && props["enabled"].is_boolean()) {
                        enabled = props["enabled"];
                    }

                    if (props.contains("admincount") && props["admincount"].is_boolean()) {
                        isAdmin = props["admincount"];
                    }
                }

                // Count stats
                if (enabled) enabledCount++;
                else disabledCount++;

                if (isAdmin) adminCount++;

                // Show user (only show important ones to avoid too much output)
                if (isAdmin || userName.find("ADMIN") != string::npos ||
                    userName.find("SVC_") != string::npos ||
                    userName.find("KRBTGT") != string::npos) {

                    cout << "user:" << userName;
                    if (!enabled) cout << " [DISABLED]";
                    if (isAdmin) cout << " (ADMIN)";
                    cout << endl;
                    cout << "   ID: " << userId << endl;

                    // Show relationships
                    if (user.contains("Aces")) {
                        int aceCount = user["Aces"].size();
                        cout << "   Permissions: " << aceCount << " ACEs" << endl;
                    }

                    cout << endl;
                }
            }

            cout << "User Statistics:" << endl;
            cout << "   • Enabled users: " << enabledCount << endl;
            cout << "   • Disabled users: " << disabledCount << endl;
            cout << "   • Admin users: " << adminCount << endl;

        }
        catch (exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }

    // ==================== GROUPS FILE ====================
    void loadAndShowGroups() {
        cout << "\n3️)- SECURITY GROUPS\n";
        cout << "===================\n";

        string filename = "data/20250729161807_groups.json";
        ifstream file(filename.c_str());

        if (!file) {
            cout << "File not found: " << filename << endl;
            return;
        }

        try {
            json data;
            file >> data;

            if (!data.contains("data")) return;

            int count = data["data"].size();
            objectCounts["Groups"] = count;
            cout << "Found " << count << " Security Groups:\n\n";

            int highValueCount = 0;
            int adminGroupCount = 0;

            for (size_t i = 0; i < data["data"].size(); i++) {
                json group = data["data"][i];

                // Get group info
                string groupId = group["ObjectIdentifier"];
                string groupName = "Unknown";
                bool highValue = false;
                bool isAdmin = false;

                if (group.contains("Properties")) {
                    json props = group["Properties"];

                    if (props.contains("name") && props["name"].is_string()) {
                        groupName = props["name"];
                    }

                    if (props.contains("highvalue") && props["highvalue"].is_boolean()) {
                        highValue = props["highvalue"];
                    }

                    if (props.contains("admincount") && props["admincount"].is_boolean()) {
                        isAdmin = props["admincount"];
                    }
                }

                // Count stats
                if (highValue) highValueCount++;
                if (isAdmin) adminGroupCount++;

                // Show important groups
                if (highValue || isAdmin || groupName.find("ADMIN") != string::npos) {
                    cout << "group: " << groupName;
                    if (highValue) cout << " [HIGH VALUE]";
                    if (isAdmin) cout << " ⚠(ADMIN)";
                    cout << endl;

                    // Show members
                    if (group.contains("Members")) {
                        int memberCount = group["Members"].size();
                        cout << "   Members: " << memberCount << endl;

                        // Store for summary
                        for (size_t j = 0; j < group["Members"].size(); j++) {
                            json member = group["Members"][j];
                            string memberId = member["ObjectIdentifier"];
                            string memberType = member["ObjectType"];
                            groupMembers[groupName].push_back(memberId);
                        }
                    }

                    cout << endl;
                }
            }

            cout << "Group Statistics:" << endl;
            cout << "   • High-value groups: " << highValueCount << endl;
            cout << "   • Admin groups: " << adminGroupCount << endl;

        }
        catch (exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }

    // ==================== COMPUTERS FILE ====================
    void loadAndShowComputers() {
        cout << "\n4️)- COMPUTERS\n";
        cout << "=============\n";

        string filename = "data/20250729161807_computers.json";
        ifstream file(filename.c_str());

        if (!file) {
            cout << "File not found: " << filename << endl;
            return;
        }

        try {
            json data;
            file >> data;

            if (!data.contains("data")) return;

            int count = data["data"].size();
            objectCounts["Computers"] = count;
            cout << "Found " << count << " Computers:\n\n";

            for (size_t i = 0; i < data["data"].size(); i++) {
                json computer = data["data"][i];

                // Get computer info
                string computerId = computer["ObjectIdentifier"];
                string computerName = "Unknown";
                string os = "Unknown";
                bool enabled = true;

                if (computer.contains("Properties")) {
                    json props = computer["Properties"];

                    if (props.contains("name") && props["name"].is_string()) {
                        computerName = props["name"];
                    }

                    if (props.contains("operatingsystem") && props["operatingsystem"].is_string()) {
                        os = props["operatingsystem"];
                    }

                    if (props.contains("enabled") && props["enabled"].is_boolean()) {
                        enabled = props["enabled"];
                    }
                }

                cout << "computer: " << computerName;
                if (!enabled) cout << " [DISABLED]";
                cout << endl;
                cout << "   OS: " << os << endl;
                cout << "   ID: " << computerId << endl;

                // Show service accounts if available
                if (computer.contains("Properties") &&
                    computer["Properties"].contains("serviceprincipalnames")) {
                    int spnCount = computer["Properties"]["serviceprincipalnames"].size();
                    if (spnCount > 0) {
                        cout << "   Service Accounts: " << spnCount << endl;
                    }
                }

                cout << endl;
            }

        }
        catch (exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }

    // ==================== CONTAINERS FILE ====================
    void loadAndShowContainers() {
        cout << "\n5️)- CONTAINERS\n";
        cout << "==============\n";

        string filename = "data/20250729161807_containers.json";
        ifstream file(filename.c_str());

        if (!file) {
            cout << "File not found: " << filename << endl;
            return;
        }

        try {
            json data;
            file >> data;

            if (!data.contains("data")) return;

            int count = data["data"].size();
            objectCounts["Containers"] = count;
            cout << "Found " << count << " Containers:\n\n";

            // Find important containers
            for (size_t i = 0; i < data["data"].size(); i++) {
                json container = data["data"][i];

                string containerName = "Unknown";
                if (container.contains("Properties") &&
                    container["Properties"].contains("name")) {
                    containerName = container["Properties"]["name"];
                }

                // Show USERS container details
                if (containerName.find("USERS") != string::npos) {
                    cout << "container:" << containerName << endl;

                    if (container.contains("ChildObjects")) {
                        int childCount = container["ChildObjects"].size();
                        cout << "   Contains " << childCount << " objects:" << endl;

                        // Count types
                        map<string, int> typeCount;
                        for (size_t j = 0; j < container["ChildObjects"].size(); j++) {
                            json child = container["ChildObjects"][j];
                            string childType = child["ObjectType"];
                            typeCount[childType]++;
                        }

                        // Show counts
                        for (map<string, int>::iterator it = typeCount.begin(); it != typeCount.end(); ++it) {
                            cout << "     • " << it->first << ": " << it->second << endl;
                        }
                    }

                    cout << endl;
                    break; // Just show USERS container
                }
            }

        }
        catch (exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }

    // ==================== DOMAINS FILE ====================
    void loadAndShowDomains() {
        cout << "\n6️)- DOMAINS\n";
        cout << "===========\n";

        string filename = "data/20250729161807_domains.json";
        ifstream file(filename.c_str());

        if (!file) {
            cout << "File not found: " << filename << endl;
            return;
        }

        try {
            json data;
            file >> data;

            if (!data.contains("data")) return;

            int count = data["data"].size();
            objectCounts["Domains"] = count;

            for (size_t i = 0; i < data["data"].size(); i++) {
                json domain = data["data"][i];

                string domainName = "Unknown";
                bool highValue = false;

                if (domain.contains("Properties")) {
                    json props = domain["Properties"];

                    if (props.contains("name") && props["name"].is_string()) {
                        domainName = props["name"];
                    }

                    if (props.contains("highvalue") && props["highvalue"].is_boolean()) {
                        highValue = props["highvalue"];
                    }
                }

                cout << "DOMAIN: " << domainName;
                if (highValue) cout << "[HIGH VALUE TARGET]";
                cout << endl;

                // Show child objects
                if (domain.contains("ChildObjects")) {
                    int childCount = domain["ChildObjects"].size();
                    cout << "   Contains " << childCount << " child objects" << endl;
                }

                cout << endl;
            }

        }
        catch (exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }

    // ==================== GPOS FILE ====================
    void loadAndShowGPOs() {
        cout << "\n7️)- GROUP POLICY OBJECTS (GPOs)\n";
        cout << "===============================\n";

        string filename = "data/20250729161807_gpos.json";
        ifstream file(filename.c_str());

        if (!file) {
            cout << "File not found: " << filename << endl;
            return;
        }

        try {
            json data;
            file >> data;

            if (!data.contains("data")) return;

            int count = data["data"].size();
            objectCounts["GPOs"] = count;
            cout << "Found " << count << " Group Policy Objects:\n\n";

            for (size_t i = 0; i < data["data"].size(); i++) {
                json gpo = data["data"][i];

                string gpoName = "Unknown";
                if (gpo.contains("Properties") &&
                    gpo["Properties"].contains("name")) {
                    gpoName = gpo["Properties"]["name"];
                }

                cout << "gpo:  " << gpoName << endl;

                // Show GUID
                if (gpo.contains("ObjectIdentifier")) {
                    cout << "   GUID: " << gpo["ObjectIdentifier"] << endl;
                }

                cout << endl;
            }

        }
        catch (exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }

    // ==================== SUMMARY ====================
    void showCompleteSummary() {
        cout << "\n\n" << string(50, '=') << endl;
        cout << "           COMPLETE SUMMARY" << endl;
        cout << string(50, '=') << endl;

        cout << "\nOBJECT COUNTS:\n";
        cout << "-----------------\n";

        int totalObjects = 0;
        for (map<string, int>::iterator it = objectCounts.begin(); it != objectCounts.end(); ++it) {
            cout << "  " << it->first << ": " << it->second << endl;
            totalObjects += it->second;
        }

        cout << "\nTOTAL OBJECTS IN GRAPH: " << totalObjects << endl;

        // Show some insights
        cout << "\nSECURITY INSIGHTS:\n";
        cout << "--------------------\n";

        // Count relationships
        int totalRelationships = 0;
        for (map<string, vector<pair<string, string>>>::iterator it = relationships.begin();
            it != relationships.end(); ++it) {
            totalRelationships += it->second.size();
        }

        cout << "  • Total relationships (edges): " << totalRelationships << endl;

        // Show users in OUs
        if (!usersInOUs.empty()) {
            cout << "  • Users organized in OUs: ";
            for (map<string, vector<string>>::iterator it = usersInOUs.begin();
                it != usersInOUs.end(); ++it) {
                cout << it->first << "(" << it->second.size() << " users) ";
            }
            cout << endl;
        }

        // Show group memberships
        if (!groupMembers.empty()) {
            int totalMembers = 0;
            for (map<string, vector<string>>::iterator it = groupMembers.begin();
                it != groupMembers.end(); ++it) {
                totalMembers += it->second.size();
            }
            cout << "  • Total group memberships: " << totalMembers << endl;
        }

        cout << "\n" << string(50, '=') << endl;
        cout << string(50, '=') << endl;
    }
};

// ==================== MAIN FUNCTION ====================
int main() {
    BloodHoundLoader loader;
    loader.run();
    return 0;
}