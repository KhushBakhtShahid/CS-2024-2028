# Bijli Andaza

Bijli Andaza is a web-based electricity consumption and bill estimation application designed for household users in Pakistan. It uses a household’s recent electricity usage history to estimate next month’s consumption, calculates an approximate bill in Pakistani rupees, and presents energy-saving tips. The interface supports English, Roman Urdu, and Urdu.

## Features

- **Three-month usage history:** Enter electricity units and bill amounts for the previous three months.
- **Machine-learning prediction:** Estimate the next month’s electricity consumption using a trained regression model.
- **Estimated bill:** Calculate an approximate bill using unit-based tariff slabs and display a cost breakdown.
- **Bill range:** Display a low-to-high estimate around the calculated bill.
- **Energy-saving tips:** Generate suggestions using the number of air conditioners, AC temperature and usage hours, and water-pump usage.
- **Community and household events:** Select event categories that apply consumption adjustments to the predicted units.
- **Multilingual interface:** Switch between English, Roman Urdu, and Urdu.
- **Consumption chart:** Compare the three historical months with the predicted month.
- **Weather display:** Retrieve the current temperature for Lahore through Open-Meteo.
- **WhatsApp sharing:** Share a summary of the estimated result.
- **C++ calculation modules:** Use C++ programs for tariff and energy-saving calculations, with Python fallback calculations in the backend.

## Technology Stack

| Component | Technology |
|---|---|
| Frontend | HTML, CSS, JavaScript |
| Backend | Python, Flask, Flask-CORS |
| Machine learning | pandas, NumPy, scikit-learn |
| Prediction models | Linear Regression and Random Forest Regressor |
| Bill and tips calculations | C++ with `nlohmann/json` |
| Language support | JavaScript translation file and backend tip templates |
| Optional AI integration | Google Gemini API through `google-genai` |
| Weather data | Open-Meteo API |
| Chart | Chart.js |

## Project Structure

```text
bijli andaza/
├── frontend/
│   ├── index.html          # Main interface, styling, and browser-side JavaScript
│   ├── i18n.js              # Language translations and language helpers
│   └── logo.png             # Application logo
│
├── backend/
│   ├── app.py               # Flask application and prediction API
│   ├── model_training.py    # Dataset preparation and model training
│   ├── model.pkl            # Saved trained model bundle
│   ├── gemini_helper.py     # Language-aware energy-saving tip generation
│   ├── requirements.txt     # Python dependencies
│   ├── data/
│   │   └── RDDCP_dataset.csv
│   └── cpp/
│       ├── tariff_calc.cpp  # Tariff and bill calculation program
│       ├── tips_calc.cpp    # Energy-saving tips calculation program
│       ├── json.hpp         # JSON library header
│       ├── tariff_calc.exe  # Prebuilt Windows executable
│       └── tips_calc.exe    # Prebuilt Windows executable
│
└── .vscode/                 # Visual Studio Code project settings
```

## Requirements

- Python 3.9 or later
- pip
- A C++ compiler such as g++ (needed when building the C++ programs locally)
- A modern web browser

The saved model file (`backend/model.pkl`) is included in the project, so model training is not required to run the application.

## Installation and Setup

### 1. Extract the project

Extract the project ZIP archive. Open a terminal in the extracted project directory.

### 2. Open the backend directory

```bash
cd "bijli andaza/backend"
```

### 3. Create a virtual environment

```bash
python -m venv venv
```

### 4. Activate the virtual environment

**Windows Command Prompt:**

```bat
venv\Scripts\activate
```

**Windows PowerShell:**

```powershell
.\venv\Scripts\Activate.ps1
```

**macOS or Linux:**

```bash
source venv/bin/activate
```

### 5. Install Python dependencies

```bash
pip install -r requirements.txt
```

### 6. Configure the optional Gemini integration

Gemini is optional. The main prediction and bill-estimation workflow does not require a Gemini API key. To enable Gemini-generated English tip wording, create a `.env` file in the `backend` directory and add your own API key:

```env
GEMINI_API_KEY=your_api_key_here
```

The application also supports the `GOOGLE_API_KEY` environment variable. Do not publish API keys or commit a populated `.env` file to a public repository.

### 7. Run the application

From the `backend` directory, run:

```bash
python app.py
```

Open the following address in a browser:

```text
http://localhost:5000
```

The Flask application serves the frontend from the root route.

## How to Use

1. Open the application in a browser.
2. Enter the electricity units consumed in each of the previous three months.
3. Enter the bill amounts for those months.
4. Review the displayed tariff value.
5. Enter the number of ACs, AC temperature, and daily AC usage for the three months.
6. Enter water-pump usage and any other available household information.
7. Select any relevant community or household event categories.
8. Select the preferred language: English, Roman Urdu, or Urdu.
9. Run the prediction.
10. Review the predicted units, estimated bill range, bill breakdown, consumption chart, and energy-saving tips.
11. Use the WhatsApp sharing option to share the result summary.

All three historical unit values must be greater than zero for the prediction request to be accepted.

## Machine-Learning Model

The model-training script is `backend/model_training.py`. It reads `backend/data/RDDCP_dataset.csv`, prepares the dataset, creates synthetic monthly records, trains two regression models, compares their mean absolute error (MAE), and saves the selected model bundle to `backend/model.pkl`.

### Data preparation

- The script reads the first five dataset columns and maps them to consumer ID, units, income, slab, and tariff.
- Rows without a consumer ID or unit value are removed.
- Units and tariff values are converted to numeric values.
- Missing tariff values are filled using the project's tariff-slab lookup.
- Six synthetic monthly observations are generated for each consumer using seasonal multipliers of `0.85`, `0.88`, `0.95`, `1.05`, `1.15`, and `1.22`.
- Random variation is added using a normal distribution with a standard deviation of `0.05` and a fixed random seed of `42`.
- Generated monthly consumption has a minimum value of 50 units.
- The generated monthly bill is calculated as units multiplied by the tariff.

### Model training

The script trains:

- Linear Regression
- Random Forest Regressor with 100 estimators

The data is split into training and testing sets using an 80/20 split. The models are evaluated using MAE and R-squared. The model with the lower MAE is selected and saved in the model bundle.

### Prediction inputs

The backend sends five values to the saved model in this order:

1. Most recent month’s electricity units
2. Previous month’s electricity units
3. Oldest month’s electricity units
4. Most recent month’s bill
5. Tariff value supplied by the interface

The model predicts next month’s electricity consumption in units. The backend does not use the older two bill amounts as model features.

## Electricity Bill Calculation

The tariff calculator selects a per-unit rate according to the predicted consumption slab.

| Predicted units | Rate per unit (Rs.) |
|---:|---:|
| Up to 100 | 22.46 |
| 101–200 | 24.85 |
| 201–300 | 25.33 |
| 301–400 | 26.33 |
| 401–500 | 26.82 |
| 501–600 | 27.81 |
| 601–700 | 28.97 |
| Above 700 | 30.30 |

The bill calculation includes:

- Energy cost: predicted units multiplied by the selected slab rate
- GST: 17%
- Income tax: 10%
- Electricity duty: 1.5%
- Fixed charge: Rs. 200
- Meter rent: Rs. 50

The estimated bill range is calculated at approximately 5% below and 5% above the calculated total, with the range values rounded to the nearest ten rupees.

## Energy-Saving Tips

The tips calculation uses the number of ACs, AC daily usage hours, AC temperature, and water-pump usage. The C++ tips program is used when available; the backend has a Python fallback.

The calculation considers the following actions:

- Increasing the AC temperature setting by one degree.
- Reducing AC usage by up to one hour per day.
- Reducing water-pump usage by 15 minutes per day.
- A fixed fridge-related saving estimate.

The estimates use simplified assumptions, including an electricity rate of Rs. 26 per unit. Potential tips are ranked by estimated rupee savings, and up to three are returned.

## Community Event Adjustments

The backend applies adjustments based on selected event categories. Each category is counted once, and the total adjustment is capped at 25%.

| Event category | Adjustment |
|---|---:|
| Muharram | 10% |
| Wedding | 5% |
| Transformer or voltage issue | 15% |
| Generator or UPS usage | 5% |
| Other | 5% |

The backend currently uses the selected event categories, not the individual month selections, when applying these adjustments.

## API Reference

### `GET /`

Serves the frontend application.

### `GET /api/health`

Returns diagnostic information about the optional Gemini configuration and sample tip generation.

### `POST /predict`

Accepts the household’s historical usage and selected inputs, then returns the predicted units, estimated bill, and energy-saving tips.

Example request body:

```json
{
  "units_1": 290,
  "units_2": 275,
  "units_3": 250,
  "bill_1": 7400,
  "tariff": 25.33,
  "ac_count": 1,
  "ac_temp": 24,
  "ac_hours": 5,
  "water_pump_hours": 0.5,
  "community_events": [],
  "language": "en"
}
```

Example response structure:

```json
{
  "predicted_units": 0,
  "bill": {},
  "tips": [],
  "tips_structured": [],
  "total_units_saved": 0,
  "total_rs_saved": 0,
  "model_used": "",
  "model_mae": 0
}
```

The values above illustrate the response fields and are not a live prediction result.

## Current Implementation Notes

The interface collects more information than the current prediction and calculation routes use. In the supplied implementation:

- The three historical unit values, latest bill, and tariff are used as machine-learning inputs.
- AC count, average AC hours, AC temperature, and average water-pump hours are used by the energy-saving tips calculation.
- Community event categories affect predicted units through the event adjustment rules.
- The older two bill amounts are not used by the prediction model.
- Washing-machine hours, custom appliance details, and load-shedding hours are collected by the interface but are not used in the current prediction or bill calculation.
- The selected months for community events are collected by the interface, but the backend applies adjustments based on event categories only.
- The Lahore weather value is displayed by the interface but is not used by the current prediction calculation.

## C++ Calculation Programs

The C++ source files are located in `backend/cpp/`:

- `tariff_calc.cpp`
- `tips_calc.cpp`

The project includes prebuilt Windows executables. On Windows, the backend can use these executable files. On other operating systems, the C++ programs can be compiled locally if a C++ compiler is installed.

From the `backend/cpp` directory, compile using g++:

**Windows:**

```bash
g++ -std=c++11 tariff_calc.cpp -o tariff_calc.exe
g++ -std=c++11 tips_calc.cpp -o tips_calc.exe
```

**macOS or Linux:**

```bash
g++ -std=c++11 tariff_calc.cpp -o tariff_calc
g++ -std=c++11 tips_calc.cpp -o tips_calc
```

The backend includes Python fallback calculations if the C++ executable is unavailable.

## Retraining the Model

To retrain the model, activate the Python virtual environment, change to the `backend` directory, and run:

```bash
python model_training.py
```

The script reads the dataset from `backend/data/RDDCP_dataset.csv` and writes the trained model bundle to `backend/model.pkl`.

## Dependencies

The Python dependencies are listed in `backend/requirements.txt`:

- Flask
- Flask-CORS
- pandas
- NumPy
- scikit-learn
- python-dotenv
- google-genai

## Notes on Estimates

Bijli Andaza provides approximate predictions and bill calculations for household awareness and budgeting. The output is not an official electricity bill. Prediction performance depends on the supplied history and the training data. The training script creates synthetic monthly observations from the source dataset, so evaluation results represent the prepared prototype dataset.
