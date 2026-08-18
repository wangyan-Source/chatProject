const const_module = require('./config')
const Redis = require('ioredis');

const RedisCli = new Redis({
    host: const_module.redis_host,
    port: const_module.redis_port,
    password: const_module.redis_passwd,
});

RedisCli.on("error",function(err){
    console.log("RedisCli connect error");
    RedisCli.quit();
});

/*** 
*@param{*} key
* @returns
*/

async function GetRedis(key) {
    try{
        const result = await RedisCli.get(key)
        if(result === null)
        {
            
            console.log('result:','<'+result+'>','This key cannot be find...');
            return null
        }
        console.log('result:','<'+result+'>','Get key success...');
        return result
    }catch(error){
        console.log('GetRedis error is ',error);
        return null;
    }
    
}

async function QueryRedis(key) {
    try{
        const result = await RedisCli.exists(key)
        if(result === 0)
        {
            console.log('result:','<'+result+'>','This key null...')
            return null
        }
        console.log('result:','<'+result+'>','With this value...');
        return result
    }catch(error){
        console.log('QueryRedis error is ',error);
        return null;
    }
    
}

async function SetRedisExpire(key , value, exptime) {
    try{
        await RedisCli.set(key,value)
        await RedisCli.expire(key,exptime);
        return true

    }catch(error){
        console.log('SetRedisExpire error is ',error)
        return false
    }
}

function Quit( ){
    RedisCli.quit();
}

module.exports = {GetRedis,QueryRedis,Quit,SetRedisExpire}