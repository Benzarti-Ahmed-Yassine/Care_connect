// SPDX-License-Identifier: MIT
pragma solidity ^0.8.0;

contract HealthData {
    struct SensorData {
        uint256 timestamp;
        uint256 ecg;                // ECG
        uint256 bodyTemp;           // Température corporelle
        uint256 spo2;               // SpO2
        uint256 bpSystolic;         // Pression artérielle systolique
        uint256 bpDiastolic;        // Pression artérielle diastolique
        uint256 respRate;           // Rythme respiratoire
        uint256 glucose;            // Glucose sanguin
        uint256 skinHumidity;       // Humidité de la peau
        uint256 ambientTemp;        // Température ambiante
        uint256 stressLevel;        // Niveau de stress
    }

    mapping(address => mapping(uint256 => SensorData)) public dataRecords;
    mapping(address => uint256) public dataCount;

    function recordData(
        uint256 _ecg,
        uint256 _bodyTemp,
        uint256 _spo2,
        uint256 _bpSystolic,
        uint256 _bpDiastolic,
        uint256 _respRate,
        uint256 _glucose,
        uint256 _skinHumidity,
        uint256 _ambientTemp,
        uint256 _stressLevel
    ) public {
        uint256 index = dataCount[msg.sender];

        dataRecords[msg.sender][index] = SensorData({
            timestamp: block.timestamp,
            ecg: _ecg,
            bodyTemp: _bodyTemp,
            spo2: _spo2,
            bpSystolic: _bpSystolic,
            bpDiastolic: _bpDiastolic,
            respRate: _respRate,
            glucose: _glucose,
            skinHumidity: _skinHumidity,
            ambientTemp: _ambientTemp,
            stressLevel: _stressLevel
        });

        dataCount[msg.sender]++;
    }

    function getData(uint256 index) public view returns (SensorData memory) {
        require(index < dataCount[msg.sender], "Index out of bounds");
        return dataRecords[msg.sender][index];
    }

    function getLatestData() public view returns (SensorData memory) {
        require(dataCount[msg.sender] > 0, "No data recorded yet");
        return dataRecords[msg.sender][dataCount[msg.sender] - 1];
    }
}
