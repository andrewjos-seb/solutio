// 1. Import the functions you need from the SDKs you need
import { initializeApp } from "https://www.gstatic.com/firebasejs/10.7.1/firebase-app.js";
import { getDatabase, ref, onValue } from "https://www.gstatic.com/firebasejs/10.7.1/firebase-database.js";

// 2. Your web app's Firebase configuration
const firebaseConfig = {
    apiKey: "AIzaSyAHDwSLeM2yyNHIyY7bBchTvYeqSoSIRhM",
    databaseURL: "https://solutio-8e1cf-default-rtdb.firebaseio.com",
};

// 3. Initialize Firebase
const app = initializeApp(firebaseConfig);
const db = getDatabase(app);

// 4. Create a reference to the specific path
const equipmentRef = ref(db, '/hospital/equipments');

// 5. DOM Elements
const listElement = document.getElementById('equipment-list');
const loadingElement = document.getElementById('loading');

// 6. Listen for data changes
onValue(equipmentRef, (snapshot) => {
    loadingElement.style.display = 'none'; // Hide loading text
    listElement.innerHTML = ''; // Clear current list to prevent duplicates

    const data = snapshot.val();

    if (data) {
        // Check if data is an Array or an Object and loop through it
        Object.keys(data).forEach((key) => {
            const item = data[key];

            // Create HTML for each item
            const card = document.createElement('div');
            card.className = 'equipment-card';

            let content = `<div class="equipment-key">${key.replace(/_/g, ' ')}</div>`;

            if (typeof item === 'object' && item !== null) {
                content += '<ul>';
                for (const prop in item) {
                    if (prop === 'last_scanned') {
                        const date = new Date(item[prop]);
                        content += `<li><strong>${prop.replace(/_/g, ' ')}:</strong> ${date.toLocaleString()}</li>`;
                    } else {
                        content += `<li><strong>${prop.replace(/_/g, ' ')}:</strong> ${item[prop]}</li>`;
                    }
                }
                content += '</ul>';
            } else {
                content += `<div>${item}</div>`;
            }

            card.innerHTML = content;
            listElement.appendChild(card);
        });
    } else {
        listElement.innerHTML = '<p>No equipment data found.</p>';
    }
}, (error) => {
    console.error("Error reading data:", error);
    loadingElement.innerHTML = `<span style="color:red">Error: ${error.message}</span>`;
});
