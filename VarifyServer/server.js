const grpc = require('@grpc/grpc-js');
const message_proto = require('./proto');
const { v4: uuidv4 } = require('uuid');
const emailModule = require('./email');
const const_module = require('./const');
const redis_module = require('./redis');
const { code_prefix } = require('./config');


async function GetVarifyCode(call, callback) {
   
    console.log("email is ", call.request.email)
    try {
        let query_res = await redis_module.GetRedis(const_module.code_prefix + call.request.email);
        console.log('query_res is ', query_res)
        
        let uniqueId;
        if (query_res == null) {
            uniqueId = uuidv4();
        } else {
            uniqueId = query_res;
        }

        if (uniqueId.length > 4) {
            uniqueId = String(uniqueId).trim().substring(0, 4);
        }

        let bres = await redis_module.SetRedisExpire(const_module.code_prefix + call.request.email, uniqueId, 100);
        
        console.log("Redis set result is: ", bres); 

        if (!bres) {
            callback(null, {
                email: call.request.email,
                error: const_module.Errors.RedisErr
            });
            return; 
        }

        console.log("uniqueId is ", uniqueId);
        let text_str = '您的验证码为' + uniqueId + '请三分钟内完成注册';

        let mailOptions = {
            from: 'l2437938475@163.com', 
            to: call.request.email,     
            subject: '验证码',
            text: text_str
        };

        let send_res = await emailModule.SendMail(mailOptions);
        console.log("send res is ", send_res);

        if (!send_res) {

            callback(null, {
                email: call.request.email,
                error: const_module.Errors.SendMailFailed
            });
            return;
        }

        console.log("验证码发送成功");
        callback(null, {
            email: call.request.email,
            error: const_module.Errors.Success
        });

    } catch (error) {

        console.error("GetVerifyCode error: ", error);
        callback(null, {
            email: call.request.email,
            error: const_module.Errors.ServerErr
        });
    }
}
function main() {
    var server = new grpc.Server()
    server.addService(message_proto.VarifyService.service, { GetVarifyCode: GetVarifyCode })
    server.bindAsync('0.0.0.0:50051', grpc.ServerCredentials.createInsecure(), (error, port) => {
        if (error) {
            console.error('Failed to bind server:', error);
            return;
        }
        server.start()
        console.log('grpc server started on port', port)
    })
}
main()