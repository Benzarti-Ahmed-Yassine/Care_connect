const { Web3 } = require('web3');
const contractData = require('./build/contracts/HealthData.json');

const web3 = new Web3('http://127.0.0.1:7545');
const account = '0x196FFf26C0F436c6b2B7187ECe5D58e4681815c2';
const privateKey = '0x6e635ad7a1461d292201713bfef6a9c7b40f3ad096e6b702d1d687635cd8823b';
const healthContract = new web3.eth.Contract(contractData.abi, contractData.networks['*'].address);

module.exports = { web3, healthContract, account, privateKey };
